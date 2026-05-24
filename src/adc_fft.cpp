#include "main.h"
#include "arduinoFFT.h"

#include "adc_fft.h"
#include "weather.h"
#include "temp_hum.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"

u32 microseconds;
u16 samplingFrequency = 1000;  // 改为1000Hz，更适合音频采样
u32 sampling_period_us = round(1000000 * (1.0 / samplingFrequency));
double fftReal[ADC_SAMPLES]; // FFT采样输入样本数组
double fftImag[ADC_SAMPLES]; // FFT运算输出数组
ArduinoFFT<double> FFT = ArduinoFFT<double>(fftReal, fftImag, ADC_SAMPLES, samplingFrequency);

void eff_adc_fft()
{
  static u32 t = 0, dt = 20;
  static u8 fft_flag = 0;

  // 由单独的RTOS任务处理采样，这里只负责绘制
  // FFT采样已在vTask_FFTSampling中完成，fftReal中已有最新数据

  if ((millis() - t) > dt)
  {               // 读取时间，判断是否达到掉落时长
    fft_flag = 1; // 达到则标记为1
    t = millis(); // 更新时间
  }
  fill_rainbow(leds, LED_NUM, 0, 1); // 设置彩虹渐变，先填充满，然后根据取值大小填充黑色，表示熄灭灯

  // 显示前8个有效的非对称频段（bin 1-8）
  // FFT对于实数输入在bin k和bin(N-k)处对称，所以只使用前半部分
  // ADC_SAMPLES=16，有效的非镜像频段是bin 1-8
  for (u8 i = 0; i < (LED_COL >> 0); i++)
  {
    // 使用bin 1到bin 8的频段，这保证了没有对称重复
    u8 bin = i + 1;
    double magnitude = fftReal[bin];
    
    // 对幅度进行缩放处理，增加阈值过滤噪音
    double displayValue = 0;
    if (magnitude > 3000)  // 增加阈值，过滤噪音
      displayValue = (magnitude - 3000) / 500.0;  // 线性缩放，降低灵敏度
    else
      displayValue = 0;
    
    fft_draw_bar(i, displayValue, &fft_flag);
  }

  FastLED.show();
}

void fft_draw_bar(u16 idx, s16 value, u8 *flag) // 绘制函数，按序号和幅度值绘制条形块
{
  static s16 volume[LED_COL];           // 保存下降数据
  value = constrain(value, 1, LED_ROW); // 幅度限制在0-8范围内

  if (volume[idx] < value) // 采集到的数据比之前大则更新，实现上冲效果
    volume[idx] = value;

  // if (idx % 2)
  { // 余2运算判断序号是否为奇数
    for (u8 i = 0; i < LED_ROW - volume[idx]; i++)
      leds[idx * LED_ROW + i] = CRGB::Black;
  }
  // else
  // {
  //   for (u8 i = volume[idx]; i < LED_ROW; i++)
  //     leds[idx * LED_ROW + i] = CRGB::Black;
  // }

  if (*flag)
  {
    volume[idx] -= 1; // 达到时间则减小1，表示下落
    if (idx == LED_COL - 1)
      *flag = 0; // 第0-7列均更新完毕则清除标记
  }
}

