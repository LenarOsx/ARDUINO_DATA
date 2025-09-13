#define PIXEL_NUM 16
uint8_t brightness=20;
uint8_t data[PIXEL_NUM*3] = {0,0,0};//RGB pixel values
uint8_t backgroundData[PIXEL_NUM*3] = {0,0,0};//RGB pixel values
uint8_t foregroundData[PIXEL_NUM*3] = {0,0,0};//RGB pixel values

bool setPixel(uint8_t id, uint8_t r, uint8_t g, uint8_t b, bool isSetBackground = false)
{
  uint8_t rbg = round((r * brightness)/255);
  uint8_t gbg = round((g * brightness)/255);
  uint8_t bgb = round((b * brightness)/255);
	if(id>=PIXEL_NUM)
		return false;
  if(!isSetBackground){
    foregroundData[id*3] = gbg;
    foregroundData[id*3+1] = rbg;
    foregroundData[id*3+2] = bgb;
  }
	else{
    backgroundData[id*3] = gbg;
    backgroundData[id*3+1] = rbg;
    backgroundData[id*3+2] = bgb;
  }
	return true;
}

#include <stdio.h>

//#include "bomb.h"
/*OLED*/

//#define SYSCLK_FREQ_8MHz_HSI    8000000
//#define SYSCLK_FREQ_24MHZ_HSI   HSI_VALUE
#define SYSCLK_FREQ_48MHZ_HSI   48000000

#define PWM_MODE1   0
#define PWM_MODE2   1

/* PWM Output Mode Selection */
//#define PWM_MODE PWM_MODE1
#define PWM_MODE PWM_MODE1

#include "CHButton.h"
#define pwmPSControlPin PA1 //Ya Asignado en funcion pwm init
#define powerButtonPin PC1
#define leftButtonPin PA2
#define rightButtonPin PC2
#define ledPin PC4


bool interrupAwake = false;
volatile unsigned long lastInterruptAwake = 0;
int interruptAwakeTime = 3000;

bool isSystemClockSet = false;
bool isPowerOn = true;
bool isOutputOn = false;
bool isLedOutputOn = true;

u8  pwmControlInitValue = 100;
u8  pwmControlValue = pwmControlInitValue;
u8  lastPwmControlValue = pwmControlValue;
u8  pwmControlStepValue = 1;

u16 batteryVoltage = 0;
u16 internalReferenceValue = 0;
CHButton buttonPower(powerButtonPin);
CHButton buttonLeft(leftButtonPin);
CHButton buttonRight(rightButtonPin);

//LED EFFECT VARIABLES
long ledEffectLastMillis = 0;
long lastFadeMillis = 0;
int ledEffectSpeed = 100;
uint8_t ledNum = 0;
uint8_t foregroundRed=0;
uint8_t foregroundGreen=255;
uint8_t foregroundBlue=0;
uint8_t ledTail = 4;
uint8_t effectBrightnessStep = 0;
uint8_t currentBackgroundEffect = 0;
uint8_t maxBackgroundEffectNum = 12;


unsigned long tick = 500;
unsigned long lastTick = 0;




void powerOffGPIO(){

  isPowerOn = false;
  isOutputOn = false;
  isLedOutputOn = false;
}

void reconfigGPIO(){
  
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
  GPIO_PinRemapConfig(AFIO_PCFR1_PA12_REMAP, DISABLE);


  // ADC_Function_Init();
  // pinMode(pwmPSControlPin, OUTPUT);

  pwmControlValue = pwmControlInitValue;
  //TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,0);
  //TIM1_PWMOut_Init_pwmPSOnOffControl(100,480-1,50);
  

  //pinMode(psFeedbackVoltageFeedbackPin,INPUT);
  pinMode(powerButtonPin, INPUT_PULLUP);
  pinMode(leftButtonPin, INPUT_PULLUP);
  pinMode(rightButtonPin, INPUT_PULLUP);
  buttonPower.Reset();
  buttonLeft.Reset();
  buttonRight.Reset();
  ledEffectLastMillis=millis();
  lastFadeMillis=millis();
  delay(10);
}






void setSystemClock(){
  SetSysClockTo_48MHZ_HSI();
  SystemCoreClockUpdate();
  systick_init();
  isSystemClockSet=true;
  Delay_Init();
}

void systick_init(void)
{
    SysTick->SR  = 0;
    SysTick->CTLR= 0;
    SysTick->CNT = 0;
    SysTick->CMP = SystemCoreClock / 1000 - 1;
    SysTick->CTLR= 0xF;
    NVIC_SetPriority(SysTicK_IRQn,0xFF);
    NVIC_EnableIRQ(SysTicK_IRQn);
}

void goToSleep(){
  // buttonPower.Reset();
  // buttonLeft.Reset();
  // buttonRight.Reset();
  //setSystemClock();
  //Serial.println("going to sleep...");
  delay(10);
  GPIOA->CFGLR = 0b01;
  GPIOD->CFGLR = 0b01;
  GPIOC->CFGLR = 0b01;

  attachInterrupt(powerButtonPin,GPIO_Mode_IPU,interruptHandle,EXTI_Mode_Interrupt, EXTI_Trigger_Falling);
  delay(10);
  
  // SLEEP
  //PWR->CTLR &= CTLR_PLS_MASK;
  //PWR->CTLR |= PWR_CTLR_PDDS;//Power Down Deepsleep
  PWR->CTLR |= (1<<1);//Low-Power Deepsleep
  NVIC->SCTLR |= (1 << 2);
  // if(!isInit){
  //   NVIC->SCTLR |= (1 << 31);//reset on
  // }
  __WFI();
  NVIC->SCTLR &= ~(1 << 2);
  //NVIC->SCTLR &= ~(1 << 31);//reset off
  //PWR_EnterSTANDBYMode(PWR_STANDBYEntry_WFI);
  // SLEEP

  //WAKE SW
  RCC->APB2PCENR |= RCC_APB2Periph_GPIOD;
	GPIOD->CFGLR &= ~(0xf<<(4*0));
	GPIOD->CFGLR |= (GPIO_Speed_10MHz | GPIO_Mode_Out_PP)<<(4*0);
	GPIOD->BSHR = 1;	
  //WAKE SW

  setSystemClock(); //PARA PROBAR SI AL IR A DEEP SLEEP HAY QUE VOLVER A CONFIGURAR
  //Serial.begin(115200);
  //Serial.print("SystemClk:");
  //Serial.println(SystemCoreClock);
  powerOffGPIO();
  interrupAwake = true;
  detachInterrupt(powerButtonPin);
  reconfigGPIO();
}

void interruptHandle(){
  interrupAwake = true;
  lastInterruptAwake = millis();
  // detachInterrupt(powerButtonPin);
}

static void SetSysClockTo_48MHZ_HSI(void)
{
    /* Flash 0 wait state */
    FLASH->ACTLR &= (uint32_t)((uint32_t)~FLASH_ACTLR_LATENCY);
    FLASH->ACTLR |= (uint32_t)FLASH_ACTLR_LATENCY_1;

    /* HCLK = SYSCLK = APB1 */
    RCC->CFGR0 |= (uint32_t)RCC_HPRE_DIV1;

    /* PLL configuration: PLLCLK = HSI * 2 = 48 MHz */
    RCC->CFGR0 &= (uint32_t)((uint32_t)~(RCC_PLLSRC));
    RCC->CFGR0 |= (uint32_t)(RCC_PLLSRC_HSI_Mul2);

    /* Enable PLL */
    RCC->CTLR |= RCC_PLLON;
    /* Wait till PLL is ready */
    while((RCC->CTLR & RCC_PLLRDY) == 0)
    {
    }
    /* Select PLL as system clock source */
    RCC->CFGR0 &= (uint32_t)((uint32_t)~(RCC_SW));
    RCC->CFGR0 |= (uint32_t)RCC_SW_PLL;    
    /* Wait till PLL is used as system clock source */
    while ((RCC->CFGR0 & (uint32_t)RCC_SWS) != (uint32_t)0x08)
    {
    }
}

u16 Get_ADC_Val(u8 ch)
{
    u16 val;

    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_241Cycles);
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);

    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    val = ADC_GetConversionValue(ADC1);

    return val;
}

void ADC_Function_Init(void)
{
    ADC_InitTypeDef  ADC_InitStructure = {0};
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    // GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    // GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    // GPIO_Init(GPIOC, &GPIO_InitStructure);

    ADC_DeInit(ADC1);
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_Calibration_Vol(ADC1, ADC_CALVOL_50PERCENT);
    ADC_DMACmd(ADC1, ENABLE);
    ADC_Cmd(ADC1, ENABLE);

    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
}


void getBatteryVoltage(){
  int delayValue = 200;
  int batteryLowVoltage = 300;
  internalReferenceValue = Get_ADC_Val(8);
  internalReferenceValue = Get_ADC_Val(8);
  internalReferenceValue = Get_ADC_Val(8);
  batteryVoltage = (120*1023)/internalReferenceValue;
  u8 unidades = batteryVoltage % 10;
  u8 decenas = (batteryVoltage / 10) % 10;
  u8 centenas = (batteryVoltage / 100) % 10;
  if(unidades >= 5){
    decenas++;
  }
  if(decenas>=10){
    centenas++;
    decenas=0;
  }
  //Serial.print("battery voltage:");
  //Serial.print(centenas);         
  //Serial.print(".");
  //Serial.println(decenas);
  u8 i=0;
  u8 x=0;
  if(batteryVoltage <= batteryLowVoltage){
    for(x=0;x < centenas;x++){
      for(i = 0; i < PIXEL_NUM; ++i){
        setPixel(i,255,0, 0);
      }
      WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
      delay(delayValue);
      for(i = 0; i < PIXEL_NUM; ++i){
        setPixel(i,0,0,0);
      }
      WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
      delay(delayValue);
    }
    // goToSleep();
  }
  for(x=0;x < centenas;x++){
    for(i = 0; i < PIXEL_NUM; ++i){
	    setPixel(i,0,0, 255);
    }
    WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
    delay(delayValue);
    for(i = 0; i < PIXEL_NUM; ++i){
	    setPixel(i,0,0,0);
    }
    WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
    delay(delayValue);
  }
  for(x=0;x < decenas;x++){
    for(i = 0; i < PIXEL_NUM; ++i){
	    setPixel(i,0,255, 0);
    }
    WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
    delay(delayValue);
    for(i = 0; i < PIXEL_NUM; ++i){
	    setPixel(i,0,0,0);
    }
    WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
    delay(delayValue);
  }
  

}

void WS2812BSimpleSend( GPIO_TypeDef * port, int pin, uint8_t * data, int len_in_bytes )
{
  int port_id = (((intptr_t)port-(intptr_t)GPIOA)>>10);
  RCC->APB2PCENR |= (RCC_APB2Periph_GPIOA<<port_id);  // Make sure port is enabled.

  int poffset = (pin*4);
  port->CFGLR = ( port->CFGLR & (~(0xf<<poffset))) | ((GPIO_Speed_2MHz | GPIO_Mode_Out_PP)<<(poffset));

  int maskon = 1<<pin;
  int maskoff = 1<<(16+pin);

  port->BSHR = maskoff;

  uint8_t * end = data + len_in_bytes;
  while( data != end )
  {
    uint8_t byte = *data;

    int i;
    for( i = 0; i < 8; i++ )
    {
      if( byte & 0x80 )
      {
        // WS2812B's need AT LEAST 625ns for a logical "1"
        port->BSHR = maskon;
        DelaySysTick(25);
        port->BSHR = maskoff;
        DelaySysTick(1);
      }
      else
      {
        // WS2812B's need BETWEEN 62.5 to about 500 ns for a logical "0"
  #ifndef WS2812BSIMPLE_NO_IRQ_TWEAKING
        __disable_irq();
  #endif
        port->BSHR = maskon;
        asm volatile( "nop\nnop\nnop\nnop" );
        port->BSHR = maskoff;
  #ifndef WS2812BSIMPLE_NO_IRQ_TWEAKING
        __enable_irq();
  #endif
        DelaySysTick(15);
      }
      byte <<= 1;
    }

    data++;
  }

  port->BSHR = maskoff;
}

void DelaySysTick( uint32_t n )
{
  uint32_t targend = SysTick->CNT + n;
  while( ((int32_t)( SysTick->CNT - targend )) < 0 );
}

void setBackground(uint8_t r, uint8_t g, uint8_t b ){
  for(int i = 0; i < PIXEL_NUM; ++i){
	    setPixel(i,r,g,b,true);
    }
}
void setForeground(uint8_t r, uint8_t g, uint8_t b ){
  for(int i = 0; i < PIXEL_NUM; ++i){
	    setPixel(i,r,g,b);
    }
}
void display(){
  // //  WS2812BSimpleSend(GPIOC, 4, backgroundData, PIXEL_NUM*3);
  //  WS2812BSimpleSend(GPIOC, 4, backgroundData, PIXEL_NUM*3);
  //  delay(10);
  //  WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3);

  for (int i = 0; i < PIXEL_NUM; ++i) {
      data[i*3] = backgroundData[i*3];
      data[i*3+1] = backgroundData[i*3+1];
      data[i*3+2] = backgroundData[i*3+2];
  }

  for (int i = 0; i < PIXEL_NUM; ++i) {
    if(foregroundData[i*3] != 0 || foregroundData[i*3+1] || 0 && foregroundData[i*3+2] || 0){
      data[i*3] = foregroundData[i*3];
      data[i*3+1] = foregroundData[i*3+1];
      data[i*3+2] = foregroundData[i*3+2];
    }
    // if(foregroundData[i*3] != 0){
    //   data[i*3] = foregroundData[i*3];//g
    // }
    // if(foregroundData[i*3+1] != 0){
    //   data[i*3+1] = foregroundData[i*3+1];//r
    // }
    // if(foregroundData[i*3+2] != 0){
    //   data[i*3+2] = foregroundData[i*3+2];///b
    // }
  }

  // for(int i = 0; i < PIXEL_NUM; ++i){
  //   if(foregroundData[i*3] != 0 && foregroundData[i*3+1] != 0 && foregroundData[i*3+2] != 0){
  //     backgroundData[i*3] = foregroundData[i*3];
  //     backgroundData[i*3+1] = foregroundData[i*3+1];
  //     backgroundData[i*3+2] = foregroundData[i*3+2];
  //   }
  // }
  WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3);
    
}
void turnOffForegroundLeds(){
  for(int i = 0; i < PIXEL_NUM; ++i){
    setPixel(i,0,0,0);
  }
  display();
  isLedOutputOn = false;
}
void turnOffBackgroundLeds(){
  for(int i = 0; i < PIXEL_NUM; ++i){
    setPixel(i,0,0,0,true);
  }
}
void hue(uint8_t brightnessHue = 255){
  uint8_t stepSize = round(PIXEL_NUM/3);
  uint8_t step = round(255/(stepSize));
  uint8_t offsetPos = 0;
  uint8_t rpos = offsetPos + 1;
  uint8_t gpos = offsetPos + stepSize + 1;
  uint8_t bpos = offsetPos + stepSize * 2 +1;
  uint8_t r = 255;
  uint8_t g = 0;
  uint8_t b = 0;
  uint8_t y = 0;
  turnOffBackgroundLeds();
  for(int i = 0; i < PIXEL_NUM; ++i){
      y = i + 1;

      

      if(y == rpos){
        r = 255;
      }
      else if(y > rpos && y < gpos){
        r -= step;
      }
      else if(y <= PIXEL_NUM && y > bpos)
      {
        r += step;
      }
      else{
        r=0;
      }

      if(y == gpos){
        g = 255;
      }
      else if(y > gpos && y < bpos){
        g -= step;
      }
      else if(y < gpos && y > rpos)
      {
        g += step;
      }
      else{
        g=0;
      }
      if(y == bpos){
        b = 255;
      }
      else if(y > bpos && y < PIXEL_NUM ){
        b -= step;
      }
      else if(y < bpos && y > gpos){
        b += step;
      }
      else{
        b=0;
      }
      uint8_t rbg = round((r * brightnessHue)/255);
      uint8_t gbg = round((g * brightnessHue)/255);
      uint8_t bbg = round((b * brightnessHue)/255);
	    setPixel(i,rbg,gbg,bbg,true);
	    // setPixel(i,r,g,b,true);
  }
}

void hue2(uint8_t brightnessHue = 100){
  
  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  turnOffBackgroundLeds();
  uint32_t half = round(PIXEL_NUM/2);
  for(int i = 0; i < PIXEL_NUM; ++i){
      
      if(i<half){
        r=255;
        g=255;
        b=0;

      }
      else{
        r=0;
        g=0;
        b=255;
      }
      uint8_t rbg = round((r * brightnessHue)/255);
      uint8_t gbg = round((g * brightnessHue)/255);
      uint8_t bbg = round((b * brightnessHue)/255);
	    setPixel(i,rbg,gbg,bbg,true);
	    // setPixel(i,r,g,b,true);
  }
}



long fadeSpeed = 4;
uint8_t fadeVal = 0;
bool isFading = false;
void fade(uint8_t r, uint8_t g, uint8_t b){
  if(millis()-lastFadeMillis >= fadeSpeed){
    lastFadeMillis = millis();
    if(isFading){
      if((fadeVal-1) <0)
      {
        fadeVal = 0;
        isFading = false;
      }
      else{
        fadeVal--;
      }
    }
    else{
      if((fadeVal+1) > 255)
      {
        fadeVal = 255;
        isFading = true;
      }
      else{
        fadeVal++;
      }
    }
    r = round(r*fadeVal/255);
    g = round(g*fadeVal/255);
    b = round(b*fadeVal/255);
    for(int i = 0; i < PIXEL_NUM; ++i){
      setPixel(i,r,g,b,true);
    }
    
  }
}
void animatedBackground(){
  switch(currentBackgroundEffect){
    case 10 : fade(255,0,0);
    break;
    case 11 : fade(0,255,0);
    break;
    case 12 : fade(0,0,255);
    break;
  }
}

bool isReverseDirection1 = false;
void ledEffect(uint8_t effectBrightness = 100){
  // animatedBackground();
  effectBrightnessStep = round(effectBrightness/(ledTail+1));
  if(millis() - ledEffectLastMillis >= ledEffectSpeed){
    ledEffectLastMillis = millis();
    for(int i = 0; i < PIXEL_NUM; ++i){
      setPixel(i,0,0,0);
    }
    for(uint8_t i = 0 ; i < ledTail ; i++)
    {
      int ledToUpdate = ledNum - i;
      if(ledToUpdate < 0){
        ledToUpdate = PIXEL_NUM - abs(ledToUpdate);
      }
      // uint8_t fgRed = round(foregroundRed*effectBrightness/255) - (effectBrightnessStep * i);
      // uint8_t fgGreen = round(foregroundGreen*effectBrightness/255) - (effectBrightnessStep * i);
      // uint8_t fgBlue = round(foregroundBlue*effectBrightness/255) - (effectBrightnessStep * i);
      setPixel((PIXEL_NUM-1) - ledToUpdate,foregroundRed,foregroundGreen,foregroundBlue);
    }
    // delay(ledEffectSpeed);
    display();
  
    ledNum++;
    if(ledNum >= PIXEL_NUM){
      ledNum = 0;
    }
  }
}
void ledEffect1(uint8_t effectBrightness = 100){
  // animatedBackground();
  effectBrightnessStep = round(effectBrightness/(ledTail+1));
  if(millis() - ledEffectLastMillis >= ledEffectSpeed){
    ledEffectLastMillis = millis();
    for(int i = 0; i < PIXEL_NUM; ++i){
      setPixel(i,0,0,0);
    }
    for(uint8_t i = 0 ; i < ledTail ; i++)
    {
      int ledToUpdate = ledNum - i;
      if(ledToUpdate < 0){
        ledToUpdate = PIXEL_NUM - abs(ledToUpdate);
      }
      // uint8_t fgRed = round(foregroundRed*effectBrightness/255) - (effectBrightnessStep * i);
      // uint8_t fgGreen = round(foregroundGreen*effectBrightness/255) - (effectBrightnessStep * i);
      // uint8_t fgBlue = round(foregroundBlue*effectBrightness/255) - (effectBrightnessStep * i);
      setPixel(ledToUpdate,foregroundRed,foregroundGreen,foregroundBlue);
    }
    // delay(ledEffectSpeed);
    display();
  
    ledNum++;
    if(ledNum >= PIXEL_NUM){
      ledNum = 0;
    }
  }
}
bool isReverseDirection = false;
void ledEffect2(uint8_t effectBrightness = 100){
  // animatedBackground();
  uint32_t half = round(PIXEL_NUM/2);
  if(millis() - ledEffectLastMillis >= ledEffectSpeed){
    ledEffectLastMillis = millis();
    for(int i = 0; i < PIXEL_NUM; ++i){
      setPixel(i,0,0,0);
    }
    if(isReverseDirection){
      ledNum--;
      if(ledNum <=0){
        isReverseDirection = false;
      }
    }
    else{
      ledNum++;
      if(ledNum >= half-1){
        isReverseDirection = true;
      }
    }
    for(uint8_t i = 0 ; i < ledTail ; i++)
    {
      int ledToUpdateL = ledNum - i;

      int ledToUpdateR = ((PIXEL_NUM-1) - ledNum) + i;
      if(ledToUpdateL < 0){
        // ledToUpdate = PIXEL_NUM - abs(ledToUpdate);
        ledToUpdateL = 0;
      }
      if(ledToUpdateR > (PIXEL_NUM-1)){
      
        ledToUpdateR = PIXEL_NUM-1;
      }
      // uint8_t fgRed = round(foregroundRed*effectBrightness/255) - (effectBrightnessStep * i);
      // uint8_t fgGreen = round(foregroundGreen*effectBrightness/255) - (effectBrightnessStep * i);
      // uint8_t fgBlue = round(foregroundBlue*effectBrightness/255) - (effectBrightnessStep * i);
      setPixel(ledToUpdateL,foregroundRed,foregroundGreen,foregroundBlue);
      setPixel(ledToUpdateR,foregroundRed,foregroundGreen,foregroundBlue);
    }
    // setPixel(ledNum,foregroundRed,foregroundGreen,foregroundBlue);
    // setPixel((PIXEL_NUM-1) - ledNum,foregroundRed,foregroundGreen,foregroundBlue);
    // delay(ledEffectSpeed);
    display();
  }
}




void powerButtonLongPress(int clickCount){
  isPowerOn = !isPowerOn;
  if(isPowerOn){
    isLedOutputOn = true;
    detachInterrupt(powerButtonPin);
    //Serial.println("Turning on...");
    delay(10);
  }
  else{
    isLedOutputOn = false;
    //Serial.println("Turning off...");
    delay(10);
    powerOffGPIO();
  }
  interrupAwake = false;
}

void powerButtonClick1(){
  if(!isPowerOn)return;
  currentBackgroundEffect++;
  if(currentBackgroundEffect > maxBackgroundEffectNum)currentBackgroundEffect = 0;
  switch(currentBackgroundEffect){
    case 1 : 
      hue(100);
      break;
    case 2 : setBackground(255,0,0);//r
    break;
    case 3 : setBackground(0,255,0);//g
    break;
    case 4 : setBackground(0,0,255);//b
    break;
    case 5 : setBackground(255,255,0);//rg
    break;
    case 6 : setBackground(255,0,255);//rb
    break;
    case 7 : setBackground(0,255,255);//gb
    break;
    case 8 : setBackground(255,255,255);//rgb
    break;
    case 9 : hue2(200);//rgb
    break;
    case 10 ://rgb
    break;
    case 11 ://rgb
    break;
    default:
      turnOffBackgroundLeds();
    
  }
  
}
void powerButtonClick2(){
  if(!isPowerOn)return;
  foregroundRed = random(255);
  foregroundGreen = random(255);
  foregroundBlue = random(255);
  // turnOffBackgroundLeds();
  // hue();
  // display();
}
void powerButtonClick3(){
  
}


void leftButtonLongPress(int clickCount){
  
}
void leftButtonClick1(){
  foregroundRed =255;
  foregroundGreen = 0;
  foregroundBlue =0;
  uint8_t step = 50;
 if(ledEffectSpeed<=50){
    step = 2;
  }
  ledEffectSpeed += step;
  if(ledEffectSpeed >= 1000){
    ledEffectSpeed =1000;
  }
}
void leftButtonClick2(){
  
}
void leftButtonClick3(){
  
}

void rightButtonLongPress(int clickCount){
  
}
void rightButtonClick1(){
  foregroundRed =0;
  foregroundGreen = 255;
  foregroundBlue =255;
  uint8_t step = 50;
  if(ledEffectSpeed<=50){
    step = 2;
  }
  ledEffectSpeed -= step;
  if(ledEffectSpeed<= 2){
    ledEffectSpeed =20;
  }
 
}
void rightButtonClick2(){
  
}
void rightButtonClick3(){
  
}
void setup() {
  setSystemClock();
  delay(500);
  reconfigGPIO();
  buttonPower.AttachLongPress(powerButtonLongPress);
  buttonPower.AttachClick(1,powerButtonClick1);
  buttonPower.AttachClick(2,powerButtonClick2);
  buttonPower.AttachClick(3,powerButtonClick3);

  buttonLeft.AttachLongPress(leftButtonLongPress);
  buttonLeft.AttachClick(1,leftButtonClick1);
  buttonLeft.AttachClick(2,leftButtonClick2);
  buttonLeft.AttachClick(3,leftButtonClick3);

  buttonRight.AttachLongPress(rightButtonLongPress);
  buttonRight.AttachClick(1,rightButtonClick1);
  buttonRight.AttachClick(2,rightButtonClick2);
  buttonRight.AttachClick(3,rightButtonClick3);
  setBackground(0,0,0);
  display();
  delay(1000);
  // goToSleep();
}
void loop() {
  if((millis() - lastInterruptAwake >= interruptAwakeTime) && interrupAwake){
    interrupAwake = false;
  }//3seg y vuelve a deep sleep sino se enciende en ese tiempo


  if(!isPowerOn && !interrupAwake){
    //Serial.println("loop power off...");
    turnOffBackgroundLeds();
    display();
    turnOffForegroundLeds();
    delay(500);
    goToSleep();
    ledEffectLastMillis=millis();
    lastFadeMillis=millis();
  }//si despues de 3 seg no se enciende con long press, vuelve a deepSleep

  if(isPowerOn && isLedOutputOn){
    ledEffect();
    animatedBackground();
  }
  
  
  buttonPower.Tick();
  if(isPowerOn){
    buttonLeft.Tick();
    buttonRight.Tick();
  }
  
}