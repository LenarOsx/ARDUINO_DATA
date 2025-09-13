/*LEDS*/
//#include "ws2812b_simple.h"
#define PIXEL_NUM 1
uint8_t data[PIXEL_NUM*3] = {0,0,0};//RGB pixel values

bool setPixel(uint8_t id, uint8_t r, uint8_t g, uint8_t b)
{
	if(id>=PIXEL_NUM)
		return false;
	data[id*3] = g;
	data[id*3+1] = r;
	data[id*3+2] = b;
	return true;
}
/*LEDS*/

/*OLED*/
#define SSD1306_128X32
#define SSD1306_VERTICAL
//#define SSD1306_128X64
//#define SSD1306_64X32
// SSD1306 I2C address
#define SSD1306_I2C_ADDR 0x3c

#include <stdio.h>
#include "ssd1306_i2c.h"
#include "ssd1306.h"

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
#define ws2812Pin PA2 //Ya Asignado en funcion simple send
#define outputOnOffPin PD0 //Ya Asignado en funcion pwm init
#define moduleOnOffPin PD6
#define voltmeterOnOffPin PC4
#define psFeedbackVoltageFeedbackPin PD4 //A7


#define powerButtonPin PC3
#define lefMinusButtonPin PC6
#define rightPlusButtonPin PC7

bool interrupAwake = false;
volatile unsigned long lastInterruptAwake = 0;
int interruptAwakeTime = 3000;

bool isSystemClockSet = false;
bool isPowerOn = false;
bool isOutputOn = false;

bool isVolmeterOn = false;
bool isModuleOn = false;

int minVoltage = 4.5*100;
int maxVoltage = 12*100;
int psFeedbackVoltage =0;
int setVoltage = 4.5*100;
int batteryVoltage = 0;
int voltageIDStep = 0.1*100;
u16 internalReferenceValue = 0;
u8  pwmControlInitValue = 50;
u8  pwmControlValue = pwmControlInitValue;
u8  pwmControlStepValue = 1;

int R1 = 10000;
int R2 = 30000;
int valR = (R1+R2)/R1;
CHButton buttonPower(powerButtonPin);
CHButton buttonMinus(lefMinusButtonPin);
CHButton buttonPlus(rightPlusButtonPin);
void setup() {
  TIM1_PWMOut_Init_pwmPSOnOffControl(100,480-1,1);
  delay(5000);
  setSystemClock();
  Serial.begin(115200);
  Serial.print("SystemClk Reset:");
  Serial.println(SystemCoreClock);
  delay(2000);
  delay(10);

  // if(!ssd1306_i2c_init())
	// {
  //   Serial.print("inicio");
  //   ssd1306_init();
  //   while(1)
	// 	{
  //    ssd1306_setbuf(0);
  //    //Serial.printf("Scaled Text 1, 2\n\r");
  //   ssd1306_drawstr(0,0, "sz 8x8", 1);
  //   //ssd1306_drawPixel(0,127,1);
  //    //ssd1306_drawstr_sz(0,16, "16x16", 1, fontsize_16x16);
  //    ssd1306_refresh();
  //    delay(2000);
	// 	} 
  // }

  setLedsWS2812();
  
  buttonPower.AttachLongPress(powerButtonLongPress);
  buttonPower.AttachClick(1,powerButtonClick1);
  buttonMinus.AttachClick(1,minusButtonClick1);
  buttonPlus.AttachClick(1,plusButtonClick1);
  buttonMinus.AttachClick(2,minusButtonClick2);
  buttonPlus.AttachClick(2,plusButtonClick2);
  reconfigGPIO();
  delay(1000);
  goToSleep();
}
unsigned long tick = 500;
unsigned long lastTick = 0;

int masterClockMillis = 10;
int masterClockMaxCount = 1000;
int masterClockCount = 0;
unsigned long lastMasterClockMillis = 0;

void loop() {


  if((millis() - lastInterruptAwake >= interruptAwakeTime) && interrupAwake){
    interrupAwake = false;
  }//3seg y vuelve a deep sleep sino se enciende en ese tiempo

  if(millis() - lastMasterClockMillis >= masterClockMillis){
    masterClockCount = masterClockCount + 10;
    if(isPowerOn){
      masterClockTrigger();
    }
    if(masterClockCount >= masterClockMaxCount){
      masterClockCount = 0;
    }
    lastMasterClockMillis = millis();
  }//MASTER CLOCK 10ms

  if(!isPowerOn && !interrupAwake){
    delay(10);
    Serial.println("loop power off...");
    goToSleep();
  }//si despues de 3 seg no se enciende con long press, vuelve a deepSleep

  if(isPowerOn){
    if(!isModuleOn){
      isModuleOn = true;
      //Serial.println("turning on module...");
      digitalWrite(moduleOnOffPin,HIGH);
    }
    if(!isVolmeterOn){
      isModuleOn = true;
      //Serial.println("turning on module...");
      digitalWrite(voltmeterOnOffPin,HIGH);
    }
    setPwmPSControlValue();

    if(millis() - lastTick >= tick){
      // Serial.println("looping on...");
      
      Serial.print("battery voltage:");
      Serial.println(batteryVoltage);
      Serial.print("set voltage:");
      Serial.println(setVoltage);
      Serial.print("ps feebackVoltage:");
      Serial.println(psFeedbackVoltage);
      Serial.print("ps pwm value:");
      Serial.println(pwmControlValue);
      
      
      // Serial.print("set voltage: ");
      // Serial.println(setVoltage);
      lastTick = millis();
    }
  }
  
  buttonPower.Tick();
  buttonMinus.Tick();
  buttonPlus.Tick();
}

void powerOffGPIO(){
  isModuleOn = false;
  isOutputOn = false;
  isPowerOn = false;
  digitalWrite(voltmeterOnOffPin, LOW);
  digitalWrite(moduleOnOffPin, LOW);
}

void reconfigGPIO(){
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
  GPIO_PinRemapConfig(AFIO_PCFR1_PA12_REMAP, DISABLE);
  pinMode(moduleOnOffPin, OUTPUT);
  digitalWrite(moduleOnOffPin, LOW);
  ADC_Function_Init();
  getBatteryVoltage();
  // pinMode(pwmPSControlPin, OUTPUT);
  pinMode(outputOnOffPin, OUTPUT);
  pwmControlValue = pwmControlInitValue;
  //TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,0);
  //TIM1_PWMOut_Init_pwmPSOnOffControl(100,480-1,50);
  
  pinMode(voltmeterOnOffPin, OUTPUT);
  digitalWrite(voltmeterOnOffPin, LOW);
  //pinMode(psFeedbackVoltageFeedbackPin,INPUT);
  pinMode(powerButtonPin, INPUT_PULLUP);
  pinMode(lefMinusButtonPin, INPUT_PULLUP);
  pinMode(rightPlusButtonPin, INPUT_PULLUP);
  delay(10);
}

void masterClockTrigger(){
  tenMilisTrigger();
  if(masterClockCount%10 == 0){
    hundredMilisTrigger();
  }
  if(masterClockCount%20 == 0){
    twohundredMilisTrigger();
  }
  if(masterClockCount%50 == 0){
    fivehundredMilisTrigger();
  }
  if(masterClockCount%100 == 0){
    oneSecTrigger();
  }
  if(masterClockCount%500 == 0){
    fiveSecTrigger();
  }
  if(masterClockCount%1000 == 0){
    tenSecTrigger();
  }
}
void tenMilisTrigger(){

}

void hundredMilisTrigger(){
  
}
void twohundredMilisTrigger(){
  
}

void fivehundredMilisTrigger(){
  
}

void oneSecTrigger(){
  
}

void fiveSecTrigger(){
  
}

void tenSecTrigger(){
  getBatteryVoltage();
}

void getBatteryVoltage(){
  internalReferenceValue = Get_ADC_Val(8);
  internalReferenceValue = Get_ADC_Val(8);
  internalReferenceValue = Get_ADC_Val(8);
  batteryVoltage = (120*1023)/internalReferenceValue;
  //Serial.print("battery voltage:");
  //Serial.println(batteryVoltage);
}
void getPSFedbackVoltage(){
  int psFeedbackRead = Get_ADC_Val(7); //analogRead(psFeedbackVoltageFeedbackPin);
  psFeedbackRead = Get_ADC_Val(7); //analogRead(psFeedbackVoltageFeedbackPin);
  psFeedbackRead = Get_ADC_Val(7); //analogRead(psFeedbackVoltageFeedbackPin);
  psFeedbackVoltage = valR * ((psFeedbackRead*batteryVoltage)/1023);
}
void setPwmPSControlValue(){
  if(isModuleOn && isPowerOn){
    getPSFedbackVoltage();
    if(psFeedbackVoltage > setVoltage){
      if(pwmControlValue < (100-pwmControlStepValue)){
        pwmControlValue += pwmControlStepValue;
      }
      else{
        Serial.print("Error pwm max:");
        Serial.println(pwmControlValue);
        powerOffGPIO();
        // setLedsWS2812();
      }
    }
    else{
      if(pwmControlValue > (0+pwmControlStepValue)){
        pwmControlValue -= pwmControlStepValue;
      }
    }
    updatePwmPSControl();
  }
}

void updatePwmPSControl(){
  TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,pwmControlValue);
}

void updatePwmOutputControl(){
  TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,0);
}

void powerButtonLongPress(){
  isPowerOn = !isPowerOn;
  if(isPowerOn){
    //Serial.println("Turning on...");
    delay(10);
  }
  else{
    //Serial.println("Turning off...");
    delay(10);
    powerOffGPIO();
  }
  interrupAwake = false;
}

void powerButtonClick1(){
  if(isPowerOn){
    isOutputOn = !isOutputOn;
  // Serial.print("click is output on: ");
  // Serial.println(isOutputOn);
  }
  
}

void minusButtonClick1(){
  if(isPowerOn && (setVoltage > minVoltage)){
    setVoltage = setVoltage - voltageIDStep;
  }
}
void minusButtonClick2(){
  if(isPowerOn && (setVoltage > (minVoltage+(voltageIDStep*10)))){
    setVoltage = setVoltage - voltageIDStep*10;
  }
}

void plusButtonClick1(){
  if(isPowerOn && (setVoltage < maxVoltage)){
     setVoltage = setVoltage + voltageIDStep;
  }
}
void plusButtonClick2(){
  if(isPowerOn && (setVoltage < maxVoltage-(voltageIDStep*10))){
     setVoltage = setVoltage + voltageIDStep*10;
  }
}

void setSystemClock(){
  #ifdef SYSCLK_FREQ_8MHz_HSI
    SetSysClockTo_8MHZ_HSI();
  #elif defined SYSCLK_FREQ_24MHZ_HSI
    SetSysClockTo_24MHZ_HSI();
  #elif defined SYSCLK_FREQ_48MHZ_HSI
    SetSysClockTo_48MHZ_HSI();
  #else
    SetSysClockTo_24MHZ_HSI();
  #endif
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
  //setSystemClock();
  Serial.println("going to sleep...");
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
  Serial.begin(115200);
  Serial.print("SystemClk:");
  Serial.println(SystemCoreClock);
  isPowerOn = false;
  interrupAwake = true;
  detachInterrupt(powerButtonPin);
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

static void SetSysClockTo_24MHZ_HSI(void)
{
    /* Flash 0 wait state */
    FLASH->ACTLR &= (uint32_t)((uint32_t)~FLASH_ACTLR_LATENCY);
    FLASH->ACTLR |= (uint32_t)FLASH_ACTLR_LATENCY_0;

    /* HCLK = SYSCLK = APB1 */
    RCC->CFGR0 |= (uint32_t)RCC_HPRE_DIV1;
}

static void SetSysClockTo_8MHZ_HSI(void)
{
    /* Flash 0 wait state */
    FLASH->ACTLR &= (uint32_t)((uint32_t)~FLASH_ACTLR_LATENCY);
    FLASH->ACTLR |= (uint32_t)FLASH_ACTLR_LATENCY_0;

    /* HCLK = SYSCLK = APB1 */
    RCC->CFGR0 |= (uint32_t)RCC_HPRE_DIV3;
}

void TIM1_PWMOut_Init_pwmPSFeedBackControl(u16 arr, u16 psc, u16 ccp)
{
  GPIO_InitTypeDef GPIO_InitStructure={0};
  TIM_OCInitTypeDef TIM_OCInitStructure={0};
  TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure={0};
  RCC_APB2PeriphClockCmd( RCC_APB2Periph_GPIOA | RCC_APB2Periph_TIM1, ENABLE );

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init( GPIOA, &GPIO_InitStructure );

  TIM_TimeBaseInitStructure.TIM_Period = arr;
  TIM_TimeBaseInitStructure.TIM_Prescaler = psc;
  TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
  TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
  TIM_TimeBaseInit( TIM1, &TIM_TimeBaseInitStructure);


  TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
  TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
  TIM_OCInitStructure.TIM_Pulse = ccp;
  TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
  TIM_OC2Init( TIM1, &TIM_OCInitStructure );
  
  TIM_CtrlPWMOutputs(TIM1, ENABLE );
  TIM_OC2PreloadConfig( TIM1, TIM_OCPreload_Disable );
  TIM_ARRPreloadConfig( TIM1, ENABLE );
  TIM_Cmd( TIM1, ENABLE );
}

void TIM1_PWMOut_Init_pwmPSOnOffControl(u16 arr, u16 psc, u16 ccp)
{
  
  GPIO_InitTypeDef GPIO_InitStructure={0};
    TIM_OCInitTypeDef TIM_OCInitStructure={0};
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure={0};

    RCC_APB2PeriphClockCmd( RCC_APB2Periph_GPIOC | RCC_APB2Periph_TIM1, ENABLE );

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init( GPIOC, &GPIO_InitStructure );

    TIM_TimeBaseInitStructure.TIM_Period = arr;
    TIM_TimeBaseInitStructure.TIM_Prescaler = psc;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit( TIM1, &TIM_TimeBaseInitStructure);

#if (PWM_MODE == PWM_MODE1)
  TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;

#elif (PWM_MODE == PWM_MODE2)
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM2;

#endif

    // TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCInitStructure.TIM_Pulse = ccp;
    // TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;
    TIM_OC1Init( TIM1, &TIM_OCInitStructure );

    TIM_CtrlPWMOutputs(TIM1, ENABLE );
    TIM_OC1PreloadConfig( TIM1, TIM_OCPreload_Disable );
    TIM_ARRPreloadConfig( TIM1, ENABLE );
    TIM_Cmd( TIM1, ENABLE );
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

void setLedsWS2812(){
  uint8_t i;
  for(i = 0; i < PIXEL_NUM; ++i){
	  setPixel(i,255,0, 0);
  }
  
  WS2812BSimpleSend(GPIOA, 2, data, PIXEL_NUM*3); //send data to LEDs
  delay(1000);
  for(i = 0; i < PIXEL_NUM; ++i){
	  setPixel(i,0,0, 0);
  }
  WS2812BSimpleSend(GPIOA, 2, data, PIXEL_NUM*3); //send data to LEDs
  delay(1000);
  for(i = 0; i < PIXEL_NUM; ++i){
	  setPixel(i,0,255, 0);
  }
  WS2812BSimpleSend(GPIOA, 2, data, PIXEL_NUM*3); //send data to LEDs
  delay(1000);
  for(i = 0; i < PIXEL_NUM; ++i){
	  setPixel(i,0,0, 0);
  }
  WS2812BSimpleSend(GPIOA, 2, data, PIXEL_NUM*3); //send data to LEDs
  delay(1000);
  for(i = 0; i < PIXEL_NUM; ++i){
	  setPixel(i,0,0, 255);
  }
  WS2812BSimpleSend(GPIOA, 2, data, PIXEL_NUM*3); //send data to LEDs
  delay(1000);
  for(i = 0; i < PIXEL_NUM; ++i){
	  setPixel(i,0,0, 0);
  }
  WS2812BSimpleSend(GPIOA, 2, data, PIXEL_NUM*3); //send data to LEDs
  Serial.println("Finalizado");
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
