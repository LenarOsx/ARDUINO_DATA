#define PIXEL_NUM 16
uint8_t data[PIXEL_NUM*3] = {0,0,0};//RGB pixel values
uint8_t hsvdata[3] = {0,0,0};//RGB pixel values

void CHSVtoHEX( uint8_t hue, uint8_t sat, uint8_t val )
{
    #define SIXTH1 43   // 0-42: Red->Yellow
    #define SIXTH2 85   // 43-84: Yellow->Green  
    #define SIXTH3 128  // 85-127: Green->Cyan
    #define SIXTH4 171  // 128-170: Cyan->Blue
    #define SIXTH5 213  // 171-212: Blue->Magenta
                        // 213-255: Magenta->Red

    uint16_t orc = 0; 
    uint16_t og = 0; 
    uint16_t ob = 0;

    // Sin el offset problemático
    if( hue < SIXTH1 ) // Red->Yellow
    {
        orc = 255;
        og = ((uint16_t)hue * 255) / SIXTH1;
    }
    else if( hue < SIXTH2 ) // Yellow->Green
    {
        orc = ((SIXTH2-hue) * 255) / (SIXTH2-SIXTH1);
        og = 255;
    }
    else if( hue < SIXTH3 ) // Green->Cyan
    {
        og = 255;
        ob = ((hue-SIXTH2) * 255) / (SIXTH3-SIXTH2);
    }
    else if( hue < SIXTH4 ) // Cyan->Blue
    {
        og = ((SIXTH4-hue) * 255) / (SIXTH4-SIXTH3);
        ob = 255;
    }
    else if( hue < SIXTH5 ) // Blue->Magenta
    {
        ob = 255;
        orc = ((hue-SIXTH4) * 255) / (SIXTH5-SIXTH4);
    }
    else // Magenta->Red
    {
        orc = 255;
        ob = ((256-hue) * 255) / (256-SIXTH5);
    }

    // El resto del código para saturación y valor está correcto
    uint16_t rv = val;
    if( rv > 128 ) rv++;
    uint16_t rs = sat;
    if( rs > 128 ) rs++;

    orc = (orc * val)>>8;
    og = (og * val)>>8;
    ob = (ob * val)>>8;

    orc = orc * rs + 255 * (256-rs);
    og = og * rs + 255 * (256-rs);
    ob = ob * rs + 255 * (256-rs);

    orc >>= 8;
    og >>= 8;
    ob >>= 8;
    
    hsvdata[0] = orc;
    hsvdata[1] = og; 
    hsvdata[2] = ob;
}
bool setPixel(uint8_t id, uint8_t r, uint8_t g, uint8_t b)
{
	if(id>=PIXEL_NUM)
		return false;
	data[id*3] = g;
	data[id*3+1] = r;
	data[id*3+2] = b;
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
#define ledPin PC4


bool interrupAwake = false;
volatile unsigned long lastInterruptAwake = 0;
int interruptAwakeTime = 3000;

bool isSystemClockSet = false;
bool isPowerOn = false;
bool isOutputOn = false;

u8  pwmControlInitValue = 255;
u8  pwmControlValue = pwmControlInitValue;
u8  lastPwmControlValue = pwmControlValue;
u8  pwmControlStepValue = 1;

u16 batteryVoltage = 0;
u16 internalReferenceValue = 0;
CHButton buttonPower(powerButtonPin);

void setup() {
  setSystemClock();
  Serial.begin(115200);
  Serial.print("SystemClk Reset:");
  Serial.println(SystemCoreClock);
  delay(2000);
  delay(10);

  buttonPower.AttachLongPress(powerButtonLongPress);
  buttonPower.AttachClick(1,powerButtonClick1);
  buttonPower.AttachClick(2,powerButtonClick2);
  buttonPower.AttachClick(3,powerButtonClick3);
  reconfigGPIO();
  uint8_t step = round(255/PIXEL_NUM);
    for(int x = 0; x < PIXEL_NUM ; x++){
      CHSVtoHEX(x*step,255,80);
      setPixel(x, hsvdata[0], hsvdata[1], hsvdata[2]);
      WS2812BSimpleSend(GPIOC, 4, data, PIXEL_NUM*3); //send data to LEDs
      delay(150);
    }
  
  // delay(5000);
  // goToSleep();
}
unsigned long tick = 500;
unsigned long lastTick = 0;


void loop() {


  if((millis() - lastInterruptAwake >= interruptAwakeTime) && interrupAwake){
    interrupAwake = false;
  }//3seg y vuelve a deep sleep sino se enciende en ese tiempo


  if(!isPowerOn && !interrupAwake){
    delay(10);
    //Serial.println("loop power off...");
    goToSleep();
  }//si despues de 3 seg no se enciende con long press, vuelve a deepSleep

  if(isPowerOn){
    if(!isOutputOn){
      //Serial.println("turning output on");
      turnOnOutput(800);
    }
    else if(pwmControlValue != lastPwmControlValue){
      // TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,pwmControlValue);
      // lastPwmControlValue = pwmControlValue;
    }
  }
  
  buttonPower.Tick();

}

void powerOffGPIO(){

  isPowerOn = false;
  isOutputOn = false;
}

void reconfigGPIO(){
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
  GPIO_PinRemapConfig(AFIO_PCFR1_PA12_REMAP, DISABLE);


  ADC_Function_Init();
  // pinMode(pwmPSControlPin, OUTPUT);

  pwmControlValue = pwmControlInitValue;
  //TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,0);
  //TIM1_PWMOut_Init_pwmPSOnOffControl(100,480-1,50);
  

  //pinMode(psFeedbackVoltageFeedbackPin,INPUT);
  pinMode(powerButtonPin, INPUT_PULLUP);

  delay(10);
}

void turnOnOutput(int delayValue){
  int stepIncrement = 0;
  int stepDelay = 0;
  int stepCount = 20;
  int pwmStep = 0;
  if(delayValue<stepCount){
    delayValue = stepCount;
  }
  stepIncrement = pwmControlValue/stepCount;//100/20=5
  stepDelay = delayValue/stepCount;//500/20=25
  for(int x = 0 ; x < stepCount ; x++){
    pwmStep += stepIncrement;
    TIM1_PWMOut_Init_pwmPSFeedBackControl(100,480-1,pwmStep);
    delay(stepDelay);
  }
  isOutputOn = true;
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
  getBatteryVoltage();
}
void powerButtonClick2(){
  if(!isPowerOn)return;
  lastPwmControlValue = pwmControlValue;
  //Serial.println("click 2");
  pwmControlValue = 100;
}
void powerButtonClick3(){
  if(!isPowerOn)return;
  lastPwmControlValue = pwmControlValue;
  //Serial.println("click 3");
  pwmControlValue = 75;
}
void powerButtonClick4(){
  if(!isPowerOn)return;
  lastPwmControlValue = pwmControlValue;
  //Serial.println("click 4");
  pwmControlValue = 50;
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
  TIM_OC2PreloadConfig( TIM1, TIM_OCPreload_Enable );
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
    goToSleep();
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
