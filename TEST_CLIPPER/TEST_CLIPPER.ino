

#define motorPin PA1
#define buttonPin PC1

#define PWM_MODE1   0
#define PWM_MODE2   1
/* PWM Output Mode Selection */
//#define PWM_MODE PWM_MODE1
#define PWM_MODE PWM_MODE1

long debouncing_time = 100;
volatile unsigned long last_millis;
bool isAwake = false;
bool isTurnedOn = false;
bool detach = false;
bool pwmOn = false;
int pwmVal = 0;
int velocity = 0;
int pwmVoltageVal = 0;
int buttonState;            // the current reading from the input pin
int lastButtonState = HIGH;  // the previous reading from the input pin
int buttonStateClick;            // the current reading from the input pin
int lastButtonStateClick = HIGH;  // the previous reading from the input pin

// the following variables are unsigned longs because the time, measured in
// milliseconds, will quickly become a bigger number than can be stored in an int.
unsigned long lastDebounceTime = 0;  // the last time the output pin was toggled
unsigned long lastMillisVoltage = 0;  // the last time the output pin was toggled
unsigned long debounceDelay = 500;    // the debounce time; increase if the output flickers
unsigned long lastDebounceTimeClick = 0;  // the last time the output pin was toggled
unsigned long debounceDelayClick = 20;    // the debounce time; increase if the output flickers

void TIM1_PWMOut_Init(u16 arr, u16 psc, u16 ccp)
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



void setup() {
  //SystemCoreClockUpdate();
  SetSysClockTo_48MHZ_HSI();
  SystemCoreClockUpdate();
  Serial.begin(115200);
  Serial.print("SystemClk:");
  Serial.println(SystemCoreClock);
  ADC_Function_Init();
  GPIO_PinRemapConfig(AFIO_PCFR1_PA12_REMAP, DISABLE);
  pinMode(motorPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  buttonCheckClick();
  TIM1_PWMOut_Init( 100, 480-1, 10);
  attachInterrupt(buttonPin,GPIO_Mode_IPU,interruptHandle,EXTI_Mode_Interrupt, EXTI_Trigger_Falling);
  Serial.println("setup sleeping...");
  //PWR_EnterSTANDBYMode(PWR_STANDBYEntry_WFI);
  
  
}
int reading = 0;
void loop() {
  if(detach){
    detachInterrupt(buttonPin);
    detach = false;
  }
  delay(500);
  Serial.println("looping");
  Serial.println(Get_ADC_Val(8));
  Serial.println("looping  bat");
  // Serial.println((1.2/(Get_ADC_Val(8)+0.1))*255.0);
  reading = digitalRead(buttonPin);
  buttonCheckClick();
  buttonCheckLongPress();
}

void buttonCheckLongPress(void){
  if (reading != lastButtonState) {
    // reset the debouncing timer
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == HIGH) {
        Serial.println("apagando long press..."); 
        TIM1_PWMOut_Init( 100, 120-1, 0);
        attachInterrupt(buttonPin,GPIO_Mode_IPU,interruptHandle,EXTI_Mode_Interrupt, EXTI_Trigger_Falling);
        SystemCoreClockUpdate();
        PWR_EnterSTANDBYMode(PWR_STANDBYEntry_WFI);
        Serial.println("SigoLongPress...");
      }
    }
  }
  lastButtonState = reading;
}

void buttonCheckClick(void){
  
  // check to see if you just pressed the button
  // (i.e. the input went from LOW to HIGH), and you've waited long enough
  // since the last press to ignore any noise:

  // If the switch changed, due to noise or pressing:
  if (reading != lastButtonStateClick) {
    // reset the debouncing timer
    lastDebounceTimeClick = millis();
  }
  unsigned long millisDiff = millis() - lastDebounceTimeClick;
  if (millisDiff >= debounceDelayClick &&millisDiff < debounceDelay) {
    Serial.print("millis diff");
    Serial.println(millisDiff);
    // whatever the reading is at, it's been there for longer than the debounce
    // delay, so take it as the actual current state:

    // if the button state has changed:
    if (reading != buttonStateClick) {
      buttonStateClick = reading;

      // only toggle the LED if the new button state is HIGH
      if (buttonStateClick == HIGH) {
       
        Serial.println("click..."); 
        if(velocity >= 3){
          velocity = 1;
        }
        else{
          velocity++;
        }
        
        pwmVal = map(pwmVoltageVal,0,1023,0,100);
        switch(velocity){
          case 1 : pwmVal = pwmVal + 5;
          break;
          case 2 : pwmVal = pwmVal + 15;
          break;
          case 3 : pwmVal = pwmVal + 20;
          break;
        }
        Serial.print("pwmVal:");
        Serial.println(pwmVal);
        int realPwmVal = 0;
        TIM1_PWMOut_Init( 100, 240-1, 0);
        delay(300);
        while(realPwmVal<pwmVal){
          TIM1_PWMOut_Init( 100, 240-1, realPwmVal);
          delay(10);
          realPwmVal++;
        }
      }
    }
  }
  lastButtonStateClick = reading;
}


void interruptHandle(){
  SetSysClockTo_48MHZ_HSI();
  Serial.println("interruptHandle..."); 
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