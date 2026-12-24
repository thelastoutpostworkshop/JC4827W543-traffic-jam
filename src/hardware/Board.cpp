#include "Board.h"
#include "StreetVoice.h"
#include "../graphics/Transfer.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <esp_heap_caps.h>
#include "../asm/Kernels.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#if TJ_RESISTIVE
#include "ResistiveTouch.h"
#else
#include <TAMC_GT911.h>
#include <Wire.h>
#endif
#include <driver/i2s_std.h>
#include <freertos/task.h>
#include <math.h>
#include <atomic>

namespace Board {
namespace {
constexpr int Width = 480, Height = 272, Backlight = 1;
Arduino_ESP32QSPI qspi(45 /* CS */, 47 /* SCK */, 21, 48, 40, 39 /* D0..D3 */);
Arduino_NV3041A lcd(&qspi, GFX_NOT_DEFINED, 0 /* landscape */, true /* IPS */);
bool displayReady = false;
bool touchReady = false;

#if !TJ_RESISTIVE
TAMC_GT911 digitizer(8 /* SDA */, 4 /* SCL */, 3 /* INT */, 38 /* RST */, Width, Height);

bool readGT911(uint16_t reg, uint8_t *out, size_t size) {
  Wire.beginTransmission(GT911_ADDR1);
  Wire.write(highByte(reg));
  Wire.write(lowByte(reg));
  if (Wire.endTransmission(false) || Wire.requestFrom(GT911_ADDR1, size) != size)
    return false;
  for (size_t i = 0; i < size; ++i) out[i] = Wire.read();
  return true;
}

bool startTouch() {
  // TAMC reads all 185 configuration bytes in a single transaction.
  if (Wire.setBufferSize(256) < 256) return false;
  digitizer.begin(GT911_ADDR1);
  Wire.setClock(400000);
  Wire.setTimeOut(10);
  for (unsigned attempt = 0; attempt < 4; ++attempt) {
    uint8_t id[4];
    if (readGT911(GT911_PRODUCT_ID, id, sizeof(id)) &&
        id[0] == '9' && id[1] == '1' && id[2] == '1') return true;
    delay(10);
  }
  return false;
}

#endif

// The NS4168 plays one channel. Send the same samples to both slots.
constexpr int SampleRate = 48000;
constexpr int Block = SampleRate / 200; // 5 ms
// Preserve the four original settings. Add about 3.3 dB per step above 3
// and leave almost 2 dB of headroom below signed 16-bit full scale.
constexpr int Amplitude[] = {0,360,850,1800,2640,3870,5680,8330,12200,17900,26300};
static_assert(sizeof(Amplitude)/sizeof(Amplitude[0])==MaxVolume+1);
static_assert(Amplitude[MaxVolume]<INT16_MAX);
struct Sound {
  uint16_t pitch[3];
  int blocksPerNote;
  uint8_t percent=100;
  bool impact=false;
};
constexpr Sound Sounds[] = {
    {{1047, 0, 0}, 9},       // short confirmation
    {{740, 988, 0}, 16},     // rising warning
    {{523, 392, 262}, 24},   // falling cadence
    {{1160, 1696, 0}, 10, 72}, // two short radio chirps
    {{659, 988, 1318}, 15, 78}, // on time
    {{587, 440, 294}, 14, 76},  // late
    {{410, 0, 0}, 39, 85, true}, // impact with a short noise tail
    {{554, 831, 0}, 18, 64},    // road clear
};
constexpr int SoundCount=sizeof(Sounds)/sizeof(Sounds[0]);
i2s_chan_handle_t speaker = nullptr;
TaskHandle_t player = nullptr;
// Only the presentation task writes these controls. Publish them as a
// single word so the audio task cannot see a new vehicle with the old range.
uint8_t level=1, vehicle=0, distanceGain=0, rainfall=0;
bool introPlaying=false;
std::atomic<uint32_t> parameters{1};
void publishAudio() {
  parameters.store(level | (uint32_t(vehicle)<<8) | (uint32_t(distanceGain)<<16) |
                   (uint32_t(rainfall)<<24) | (uint32_t(introPlaying)<<31));
  if (player) xTaskNotify(player,1u,eSetBits);
}

// One block of a single note. The hardware replay also uses this path to
// verify the waveform and volume range without playing loud test sounds.
void renderBlock(int16_t* samples,const Sound& sound,int note,int offset,int peak) {
  const int length = sound.blocksPerNote * Block;
  const float step = 6.28318531f * sound.pitch[note] / SampleRate;
  peak=peak*sound.percent/100;
  uint32_t noise=0x4f817a5bu+offset;
  for (int i=0;i<Block;++i) {
    const int t=offset+i;
    // Five-millisecond attack and a soft decay to zero at each note end.
    const float gain = t < Block ? float(t)/Block : float(length-1-t)/(length-1-Block);
    float phase=step*t;
    if (sound.impact) phase*=1.f-0.38f*t/length; // dropping pitch of the thud
    float tone=sinf(phase);
    if (sound.impact) {
      noise=noise*1664525u+1013904223u;
      const float hiss=float(int(noise>>16)-32768)/32768.f;
      tone=gain*(0.64f*tone+0.36f*hiss);
    }
    const int16_t sample=int16_t(peak*gain*tone);
    samples[2*i]=samples[2*i+1]=sample;
  }
}

// Keep room for the loudest possible cue and siren even before ducking.
constexpr int SirenMax=56; // fraction of the selected level, in 1/256 units
static_assert(Amplitude[MaxVolume]*(256+SirenMax)/256 < INT16_MAX);

alignas(4) int16_t sine256[256];
struct SirenVoice {
  int age=0, gain=0;
  uint32_t phase=0;
  uint8_t kind=0;

  // A short motif every four seconds gives the other cues breathing room.
  // Distance changes the level, never the position in the motif.
  void mix(int16_t* samples,uint8_t request,uint8_t proximity,int peak,bool duck) {
    if (!request && !gain) { *this={}; return; }
    if (request && request!=kind) {
      kind=request;
      age=0;
    }
    int hz, duration;
    if (kind==1) {
      hz=(age/44)%2 ? 744 : 970; // alternating ambulance tones
      duration=264;
    } else if (kind==2) {
      hz=480+3*(age<180 ? age : 360-age); // long fire engine sweep
      duration=360;
    } else {
      const int yelp=age%48;
      hz=650+26*(yelp<24 ? yelp : 48-yelp); // quick police yelp
      duration=240;
    }
    int target=0;
    if (request && age<duration) {
      target=peak*(12+(SirenMax-12)*proximity/255)/256;
      if (duck) target/=2;
      // Ease the siren in and out over 40 ms.
      if (age<8) target=target*(age+1)/8;
      if (duration-age<=8) target=target*(duration-age-1)/8;
    }
    if (target || gain) {
      // Change pitch at block boundaries while keeping phase continuous.
      const uint32_t step=uint32_t((uint64_t(hz)<<32)/SampleRate);
      const int32_t ramp[]={gain*65536,(target-gain)*65536/(Block-1)};
      phase=tj_siren(samples,Block,sine256,phase,step,ramp);
    }
    gain=target;
    age=(age+1)%800;
    if (!request) *this={};
  }
};

// Slow and fast one-pole filters shape the steady wash. Sparse, short
// resonances over it give individual drops different sizes and pitches.
// All filter and oscillator state persists across 5 ms audio blocks.
constexpr int RainMax=60; // 1/256 of the selected cue amplitude
// Each cue attacks over its first block while rain fades to 1/10 level.
static_assert(Amplitude[MaxVolume]*(256+SirenMax+RainMax/10)/256+2 < INT16_MAX);
struct RainVoice {
  uint32_t noise=0x3e4711abu, phase=0, step=0;
  int fast=0,slow=0,drop=0,until=0,gain=0;

  void mix(int16_t* samples,uint8_t rain,int peak,bool foreground,bool siren) {
    if (!peak) { gain=0; return; }
    if (!rain && !gain) return;
    const int target=peak*rain*RainMax/(32*256)/(foreground ? 10 : siren ? 2 : 1);
    int amplitude=gain*65536+32768;
    const int slope=(target-gain)*65536/(Block-1);
    for (int i=0;i<Block;++i) {
      noise=noise*1664525u+1013904223u;
      fast+=(int(noise>>16)-32768-fast)>>1;
      slow+=(fast-slow)>>4;
      if (!until) {
        until=576+int(noise&1023)+(32-rain)*36;
        phase=0;
        step=0x03000000u+((noise&0x7fe00u)<<9);
        drop=4608+int(noise>>19);
      }
      --until;
      const int splash=(sine256[phase>>24]+fast)>>1;
      phase+=step;
      const int wet=((fast-slow)>>2)+((splash*drop)>>15);
      drop-=(drop+255)>>8;
      const int sample=samples[2*i]+((wet*(amplitude>>16)+16384)>>15);
      samples[2*i]=samples[2*i+1]=int16_t(sample);
      amplitude+=slope;
    }
    gain=target;
  }
};

// Notification bit 0 wakes sleeping audio for parameter changes. Remaining
// bits retain coincident events, for example a crash followed by dispatch.
// An ending cancels stale cues and an alert takes precedence over a tap.
uint8_t takeCue(uint32_t& pending) {
  if (pending&(1u<<3)) { pending=0; return 3; }
  constexpr uint8_t priority[]={2,6,5,7,4,8,1};
  for (uint8_t id:priority) {
    if (!(pending&(1u<<id))) continue;
    pending&=~((1u<<id)|(1u<<1));
    return id;
  }
  return 0;
}

void playSounds(void *) {
  int16_t samples[Block*2];
  SirenVoice voice;
  RainVoice rain;
  static_assert(StreetVoice::Frames==Block);
  StreetVoice street;
  bool wanted=false;
  const Sound* sound=nullptr;
  uint32_t pending=0;
  int block=0, peak=0;
  uint8_t kind=0, proximity=0, wet=0;
  for (;;) {
    const bool busy=street.active() || sound || pending || kind || voice.gain || wet || rain.gain;
    uint32_t events;
    if (xTaskNotifyWait(0,UINT32_MAX,&events,busy ? 0 : portMAX_DELAY)) {
      const uint32_t params=parameters.load();
      peak=Amplitude[params&0xff];
      kind=(params>>8)&0xff;
      proximity=(params>>16)&0xff;
      wet=(params>>24)&0x7f;
      const bool introRequested=(params>>31)!=0;
      if (introRequested && !wanted && peak) {
        street.start();
        sound=nullptr;
        pending=0;
      }
      wanted=introRequested;
      pending|=events&~1u;
      if (!peak) {
        sound=nullptr;
        street={};
        pending=kind=wet=0;
        voice={};
        rain.gain=0;
        continue;
      }
    }
    const bool introBlock=street.active();
    if (!introBlock && !sound && pending) {
      const auto id=takeCue(pending);
      if (id) sound=&Sounds[id-1];
      block=0;
    }
    if (!introBlock && !sound && !kind && !voice.gain && !wet && !rain.gain) continue;
    const bool foreground=sound!=nullptr;
    if (introBlock) {
      street.render(samples,peak,!wanted);
    } else if (sound) {
      const int note=block/sound->blocksPerNote;
      const int first=block%sound->blocksPerNote*Block;
      renderBlock(samples,*sound,note,first,peak);
      ++block;
      const int next=block/sound->blocksPerNote;
      if (next>=3 || !sound->pitch[next]) sound=nullptr;
    } else {
      memset(samples,0,sizeof(samples));
    }
    voice.mix(samples,kind,proximity,peak,foreground);
    rain.mix(samples,wet,peak,foreground,voice.gain!=0);
    size_t sent=0;
    if (i2s_channel_write(speaker,samples,sizeof(samples),&sent,50)!=ESP_OK ||
        sent!=sizeof(samples)) {
      if (introBlock) Serial.println("[intro] I2S write failed");
      street={};
      sound=nullptr;
      pending=kind=wet=0;
      voice={};
      rain.gain=0;
    } else if (introBlock && !street.active()) {
      Serial.printf("[intro] %s\n",wanted ? "played 384000 frames" : "stopped");
    }
  }
}

esp_err_t startAudio() {
  for (int i=0;i<256;++i)
    sine256[i]=int16_t(32767.f*sinf(i*(6.28318531f/256)));
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channel.dma_desc_num = 4;
  channel.dma_frame_num = Block;
  channel.auto_clear_after_cb = true;
  esp_err_t status = i2s_new_channel(&channel, &speaker, nullptr);
  if (status != ESP_OK) return status;
  const i2s_std_config_t config = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SampleRate),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                      I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
          .mclk = I2S_GPIO_UNUSED,
          .bclk = GPIO_NUM_42,
          .ws = GPIO_NUM_2,
          .dout = GPIO_NUM_41,
          .din = I2S_GPIO_UNUSED,
          .invert_flags = {},
      },
  };
  status = i2s_channel_init_std_mode(speaker, &config);
  if (status == ESP_OK) status = i2s_channel_enable(speaker);
  if (status == ESP_OK) {
    if (xTaskCreatePinnedToCore(playSounds, "traffic-audio", 4096, nullptr, 2,
                                &player, 0) == pdPASS) return ESP_OK;
    player = nullptr;
    i2s_channel_disable(speaker);
    status = ESP_ERR_NO_MEM;
  }
  i2s_del_channel(speaker);
  speaker = nullptr;
  return status;
}
// The renderer can start its next frame while the LCD task consumes this
// one. Ownership of both the window list and its pixel storage crosses the
// task boundary exactly once per submission. No frames can be dropped.
Transfer transfer;
uint16_t* packed=nullptr;
SemaphoreHandle_t available=nullptr;
TaskHandle_t writer=nullptr;
uint32_t lastWrite=0;
void displayTask(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    const uint32_t start=micros();
    uint16_t* src=packed;
    for (int i=0;i<transfer.count;++i) {
      const auto& w=transfer.windows[i];
      // The non-const Arduino_GFX overload transfers rows in DMA batches.
      lcd.draw16bitRGBBitmap(w.x,w.y,src,w.w,w.h);
      src+=w.w*w.h;
    }
    lastWrite=micros()-start;
    xSemaphoreGive(available);
    // Leave idle time even when the next transfer is already waiting.
    vTaskDelay(2);
  }
}

bool startDisplayTask() {
  static_assert(Width==Transfer::Width && Height==Transfer::Height);
  packed=static_cast<uint16_t*>(heap_caps_malloc(Width*Height*2,MALLOC_CAP_SPIRAM));
  available=xSemaphoreCreateBinary();
  if (!packed || !available) return false;
  xSemaphoreGive(available);
  return xTaskCreatePinnedToCore(displayTask,"traffic-lcd",4096,nullptr,1,&writer,0)==pdPASS;
}
}  // namespace

bool begin() {
#if TJ_RESISTIVE
  Serial.printf("[board] JC4827W543R flash=%lu PSRAM=%lu heap=%lu bytes\n",
#else
  Serial.printf("[board] JC4827W543C flash=%lu PSRAM=%lu heap=%lu bytes\n",
#endif
                (unsigned long)ESP.getFlashChipSize(), (unsigned long)ESP.getPsramSize(),
                (unsigned long)ESP.getFreeHeap());
  pinMode(Backlight, OUTPUT);
  digitalWrite(Backlight, LOW);
  displayReady = lcd.begin(32000000) && lcd.width() == Width && lcd.height() == Height;
  if (!displayReady) {
    Serial.println("[display] NV3041A initialization failed");
    return false;
  }
  lcd.fillScreen(0);
  digitalWrite(Backlight, HIGH);
  Serial.println("[display] NV3041A 480x272 RGB565 QSPI 32 MHz");
#if TJ_RESISTIVE
  touchReady = Resistive::begin(lcd);
  if (!touchReady) {
    Serial.println("[touch] XPT2046 SPI initialization failed");
    lcd.setCursor(20,110);
    lcd.setTextColor(0xffff);
    lcd.setTextSize(2);
    lcd.println("XPT2046 SPI unavailable");
    return false;
  }
#else
  touchReady = startTouch();
  if (!touchReady) {
    Serial.println("[touch] GT911 unavailable at 0x5D");
    lcd.setCursor(20, 110);
    lcd.setTextColor(0xffff);
    lcd.setTextSize(2);
    lcd.println("GT911 touch unavailable");
    return false;
  }
  Serial.println("[touch] GT911 detected at 0x5D");
#endif
  if (!startDisplayTask()) {
    Serial.println("[display] could not start transfer task");
    return false;
  }
  const esp_err_t audio = startAudio();
  Serial.printf("[audio] I2S 48 kHz, external speaker output, %s\n", esp_err_to_name(audio));
  return true;
}

bool touch(int16_t &x, int16_t &y) {
  if (!touchReady) return false;
#if TJ_RESISTIVE
  return Resistive::read(x,y);
#else
  static uint32_t lastPoll = 0;
  static int16_t px = 0, py = 0;
  static int errors = 0;
  static bool down = false;
  const uint32_t now = millis();
  if (now - lastPoll >= 8) {
    lastPoll = now;
    // A clear ready bit means "no new report", even during a long press.
    uint8_t report[6];
    if (readGT911(GT911_POINT_INFO, report, sizeof(report))) {
      errors = 0;
      if (report[0] & 0x80) {
        Wire.beginTransmission(GT911_ADDR1);
        Wire.write(highByte(GT911_POINT_INFO));
        Wire.write(lowByte(GT911_POINT_INFO));
        Wire.write(uint8_t{0});
        Wire.endTransmission();
        // The controller already reports coordinates in landscape.
        const uint16_t rawX = report[2] | (report[3] << 8);
        const uint16_t rawY = report[4] | (report[5] << 8);
        down = (report[0] & 15) == 1 && rawX < Width && rawY < Height;
        if (down) {
          px = rawX;
          py = rawY;
        }
      }
    } else if (errors < 3 && ++errors == 3) {
      down = false;
    }
  }
  if (down) {
    x = px;
    y = py;
  }
  return down;
#endif
}

uint32_t present(const uint16_t* pixels,const uint32_t* rows) {
  xSemaphoreTake(available,portMAX_DELAY);
  uint32_t elapsed=lastWrite;
  lastWrite=0;
  transfer.pack(packed,pixels,rows);
  if (!transfer.count) {
    xSemaphoreGive(available);
    return elapsed;
  }
  xTaskNotifyGive(writer);
  if (!rows) {
    // Complete a menu/map change before accepting taps in its new mode.
    xSemaphoreTake(available,portMAX_DELAY);
    elapsed+=lastWrite;
    lastWrite=0;
    xSemaphoreGive(available);
  }
  return elapsed;
}

void intro(bool playing) {
  if (playing==introPlaying) return;
  introPlaying=playing;
  publishAudio();
}

void cue(uint8_t id) {
  if (player && level && id>=1 && id<=SoundCount)
    xTaskNotify(player,1u<<id,eSetBits);
}

void siren(uint8_t kind,uint8_t proximity,uint8_t rain) {
  if (kind>3) kind=0;
  if (!kind) proximity=0;
  if (rain>32) rain=32;
  if (kind==vehicle && proximity==distanceGain && rain==rainfall) return;
  rainfall=rain;
  vehicle=kind;
  distanceGain=proximity;
  if (level) publishAudio();
}

void volume(uint8_t value) {
  level = value > MaxVolume ? MaxVolume : value;
  publishAudio();
}

#if TJ_TEST
bool audioRangeTest() {
  int16_t samples[Block*2];
  int previous=-1;
  for (unsigned v=0;v<=MaxVolume;++v) {
    int peak=0;
    for (int i=0;i<3;++i) {
      const auto& sound=Sounds[i];
      for (int n=0;n<3 && sound.pitch[n];++n) {
        int notePeak=0;
        for (int b=0;b<sound.blocksPerNote;++b) {
          renderBlock(samples,sound,n,b*Block,Amplitude[v]);
          if ((!b && samples[0]) ||
              (b+1==sound.blocksPerNote && samples[2*Block-2])) return false;
          for (int i=0;i<Block;++i) {
            if (samples[2*i]!=samples[2*i+1]) return false;
            const int a=abs(int(samples[2*i]));
            if (a>notePeak) notePeak=a;
          }
        }
        if (notePeak>Amplitude[v] || notePeak*100<Amplitude[v]*95) return false;
        if (notePeak>peak) peak=notePeak;
      }
    }
    if (peak<=previous || (!v && peak)) return false;
    previous=peak;
  }
  Serial.printf("AUDIO levels=%u mute=0 old=%d max=%d pcm_peak=%d\n",
                unsigned(MaxVolume),Amplitude[3],Amplitude[MaxVolume],previous);
  return true;
}

bool sirenKernelTest() {
  // Include wraparound, negative samples, both saturation limits, silent
  // input, attack/release ramps and untouched guards on each side.
  int16_t pcm[2*Block+4];
  for (int pass=0;pass<4;++pass) {
    const int n=pass==0 ? 0 : pass==1 ? 17 : Block;
    const int32_t ramp[]={pass==2 ? 0 : 6000*65536,
                          pass==2 ? 65536*24 : pass==3 ? -65536*24 : 0};
    for (int i=0;i<2*Block+4;++i) pcm[i]=1234;
    for (int i=0;i<n;++i)
      pcm[2*i+2]=pcm[2*i+3]=i%3==0 ? 0 : i%3==1 ? 32600 : -32600;
    uint32_t phase=0xfedcba98u;
    constexpr uint32_t step=0x0793e5abu;
    const uint32_t end=tj_siren(pcm+2,n,sine256,phase,step,ramp);
    if (pcm[0]!=1234 || pcm[1]!=1234 || pcm[2*n+2]!=1234 || pcm[2*n+3]!=1234)
      return false;
    for (int i=0;i<n;++i) {
      const int base=i%3==0 ? 0 : i%3==1 ? 32600 : -32600;
      const int mix=base+((int(sine256[phase>>24])*((ramp[0]+ramp[1]*i)>>16))>>15);
      const int expected=mix<-32768 ? -32768 : mix>32767 ? 32767 : mix;
      if (pcm[2*i+2]!=expected || pcm[2*i+3]!=expected) return false;
      phase+=step;
    }
    if (phase!=end) return false;
  }
  return true;
}

bool rainTest() {
  constexpr int peak=Amplitude[MaxVolume];
  int16_t samples[Block*2];
  unsigned previous=0;
  RainVoice rain;
  for (int intensity=0;intensity<=32;intensity+=8) {
    rain={};
    unsigned energy=0;
    uint32_t last=0;
    for (int b=0;b<16;++b) {
      memset(samples,0,sizeof(samples));
      rain.mix(samples,intensity,peak,false,false);
      if (!b && samples[0]) return false;
      uint32_t hash=0;
      for (int i=0;i<Block;++i) {
        const int a=abs(int(samples[2*i]));
        if (samples[2*i]!=samples[2*i+1] || a>peak*RainMax/256) return false;
        energy+=a;
        hash=hash*33u+uint16_t(samples[2*i]);
      }
      if (intensity && b && hash==last) return false;
      last=hash;
    }
    if (intensity ? energy<=previous : energy!=0) return false;
    previous=energy;
  }
  const int full=rain.gain;
  SirenVoice siren;
  siren.age=32;
  int loudest=0;
  const auto& tap=Sounds[0];
  for (int b=-1;b<tap.blocksPerNote;++b) {
    memset(samples,0,sizeof(samples));
    if (b>=0) renderBlock(samples,tap,0,b*Block,peak);
    siren.mix(samples,1,255,peak,b>=0);
    rain.mix(samples,32,peak,b>=0,true);
    if (rain.gain!=(b<0 ? full/2 : full/10)) return false;
    for (int i=0;i<Block;++i) {
      if (samples[2*i]!=samples[2*i+1]) return false;
      const int a=abs(int(samples[2*i]));
      if (a>loudest) loudest=a;
    }
  }
  memset(samples,0,sizeof(samples));
  rain.mix(samples,0,peak,false,false);
  if (rain.gain || samples[2*Block-2]) return false;
  rain.mix(samples,32,peak,false,false);
  memset(samples,0,sizeof(samples));
  rain.mix(samples,32,0,false,false);
  if (rain.gain) return false;
  for (auto sample:samples) if (sample) return false;
  Serial.printf("RAIN gain=%d mixed_peak=%d mute=0 release=0\n",full,loudest);
  return loudest>=peak/2 && loudest<INT16_MAX;
}

bool effectsTest() {
  // RAM only. Check the three motifs at both ends of the distance range,
  // the quiet interval, a foreground cue, and the release to silence.
  int16_t samples[Block*2];
  constexpr int peak=Amplitude[MaxVolume];
  int loudest=0;
  uint32_t signatures[3]={};
  for (int k=1;k<=3;++k) {
    SirenVoice voice;
    int farPeak=0, nearPeak=0;
    for (int block=0;block<400;++block) {
      memset(samples,0,sizeof(samples));
      voice.mix(samples,k,block<32 ? 0 : 255,peak,false);
      for (int i=0;i<Block;++i) {
        const int a=abs(int(samples[2*i]));
        if (samples[2*i]!=samples[2*i+1] || a>peak*SirenMax/256+1 ||
            (block>=360 && a)) return false;
        if (block<32 && a>farPeak) farPeak=a;
        if (block>=32 && a>nearPeak) nearPeak=a;
      }
      signatures[k-1]=signatures[k-1]*33+uint16_t(samples[26]);
    }
    if (!farPeak || nearPeak<4*farPeak) return false;
    voice.age=32;
    memset(samples,0,sizeof(samples));
    voice.mix(samples,k,255,peak,false);
    memset(samples,0,sizeof(samples));
    voice.mix(samples,0,0,peak,false);
    if (voice.kind || voice.gain || samples[2*Block-1]) return false;
  }
  if (signatures[0]==signatures[1] || signatures[0]==signatures[2] ||
      signatures[1]==signatures[2]) return false;
  for (int id=4;id<=SoundCount;++id) {
    const Sound& sound=Sounds[id-1];
    SirenVoice voice;
    int effectPeak=0;
    for (int n=0;n<3 && sound.pitch[n];++n) {
      for (int b=0;b<sound.blocksPerNote;++b) {
        renderBlock(samples,sound,n,b*Block,peak);
        if ((!b && samples[0]) ||
            (b+1==sound.blocksPerNote && samples[2*Block-2])) return false;
        for (int i=0;i<Block;++i) {
          const int a=abs(int(samples[2*i]));
          if (a>effectPeak) effectPeak=a;
        }
        voice.mix(samples,1,255,peak,true);
        for (int i=0;i<Block;++i) {
          if (samples[2*i]!=samples[2*i+1]) return false;
          const int a=abs(int(samples[2*i]));
          if (a>loudest) loudest=a;
        }
      }
    }
    if (effectPeak<peak/4 || effectPeak>peak) return false;
  }
  uint32_t events=(1u<<1)|(1u<<4)|(1u<<7);
  if (takeCue(events)!=7 || takeCue(events)!=4 || events) return false;
  Serial.printf("EFFECTS sirens=3 cues=5 mixed_peak=%d\n",loudest);
  return loudest>0 && loudest<INT16_MAX;
}
#endif
}  // namespace Board
