#include "Board.h"
#include "../asm/Kernels.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <TAMC_GT911.h>
#include <Wire.h>
#include <driver/i2s_std.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <math.h>

namespace Board {
namespace {
constexpr int Width = 480, Height = 272, Backlight = 1;
Arduino_ESP32QSPI qspi(45 /* CS */, 47 /* SCK */, 21, 48, 40, 39 /* D0..D3 */);
Arduino_NV3041A lcd(&qspi, GFX_NOT_DEFINED, 0 /* landscape */, true /* IPS */);
TAMC_GT911 digitizer(8 /* SDA */, 4 /* SCL */, 3 /* INT */, 38 /* RST */, Width, Height);
bool displayReady = false;
bool touchReady = false;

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
};
constexpr Sound Sounds[] = {
    {{1047, 0, 0}, 9},       // short confirmation
    {{740, 988, 0}, 16},     // rising warning
    {{523, 392, 262}, 24},   // falling cadence
};
i2s_chan_handle_t speaker = nullptr;
TaskHandle_t player = nullptr;
uint8_t level = 1;

// One block of a single note. The hardware replay also uses this path to
// verify the waveform and volume range without playing loud test sounds.
void renderBlock(int16_t* samples,const Sound& sound,int note,int offset,int peak) {
  const int length = sound.blocksPerNote * Block;
  const float step = 6.28318531f * sound.pitch[note] / SampleRate;
  for (int i=0;i<Block;++i) {
    const int t=offset+i;
    // Five-millisecond attack and a soft decay to zero at each note end.
    const float gain = t < Block ? float(t)/Block : float(length-1-t)/(length-1-Block);
    const int16_t sample=int16_t(peak*gain*sinf(step*t));
    samples[2*i]=samples[2*i+1]=sample;
  }
}

// The task sleeps when idle. DMA clears played samples to keep the speaker
// silent. A newer command can interrupt playback at the next block boundary.
void playSounds(void *) {
  int16_t samples[Block * 2];
  const Sound *sound = nullptr;
  int block = 0, peak = 0;
  for (;;) {
    uint32_t command;
    if (xTaskNotifyWait(0, UINT32_MAX, &command, sound ? 0 : portMAX_DELAY)) {
      if (command == 0) {
        sound = nullptr;
        continue;
      }
      sound = &Sounds[(command & 0xff) - 1];
      peak = Amplitude[command >> 8];
      block = 0;
    }
    if (!sound) continue;
    const int note = block / sound->blocksPerNote;
    if (note >= 3 || !sound->pitch[note]) {
      sound = nullptr;
      continue;
    }
    const int first = block % sound->blocksPerNote * Block;
    renderBlock(samples,*sound,note,first,peak);
    size_t sent = 0;
    if (i2s_channel_write(speaker, samples, sizeof(samples), &sent, 50) != ESP_OK ||
        sent != sizeof(samples)) {
      sound = nullptr;
    }
    ++block;
  }
}

esp_err_t startAudio() {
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
}  // namespace

bool begin() {
  Serial.printf("[board] JC4827W543C flash=%lu PSRAM=%lu heap=%lu bytes\n",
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
  const esp_err_t audio = startAudio();
  Serial.printf("[audio] I2S 48 kHz, external speaker output, %s\n", esp_err_to_name(audio));
  return true;
}

bool touch(int16_t &x, int16_t &y) {
  if (!touchReady) return false;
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
}

void present(const uint16_t *pixels) {
  if (!displayReady || !pixels) return;
  // Arduino_GFX 1.7.0's RAM overload bulk-copies into the QSPI DMA buffer.
  // It only reads the source. The const overload sends a command per pixel.
  lcd.draw16bitRGBBitmap(0, 0, const_cast<uint16_t *>(pixels), Width, Height);
}

void presentStrip(int x,int y,int w,const uint16_t *image) {
  // The RAM bitmap API expects a packed rectangle. Coalesce adjacent
  // tiles into a single window and reuse the buffer after the blocking write.
  alignas(16) static uint16_t strip[Width * 16];
  for(int i=0; i<16; ++i) tj_copy(strip+i*w,image+(y+i)*Width+x,w);
  lcd.draw16bitRGBBitmap(x,y,strip,w,16);
}

void cue(uint8_t id) {
  if (player && level && id >= 1 && id <= 3)
    xTaskNotify(player, (uint32_t(level) << 8) | id, eSetValueWithOverwrite);
}

void volume(uint8_t value) {
  level = value > MaxVolume ? MaxVolume : value;
  if (!level && player) xTaskNotify(player, 0, eSetValueWithOverwrite);
}

#if TJ_TEST
bool audioRangeTest() {
  int16_t samples[Block*2];
  int previous=-1;
  for (unsigned v=0;v<=MaxVolume;++v) {
    int peak=0;
    for (const auto& sound:Sounds) {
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
#endif
}  // namespace Board
