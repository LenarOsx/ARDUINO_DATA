#define ledPin PA1
#define interruptPin PC1

volatile byte state = HIGH;
long debouncing_time = 100; //Debouncing Time in Milliseconds
volatile unsigned long last_millis;
/* PWM Output Mode Definition */
#define PWM_MODE1   0
#define PWM_MODE2   1
/* PWM Output Mode Selection */
//#define PWM_MODE PWM_MODE1
#define PWM_MODE PWM_MODE1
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
  GPIO_PinRemapConfig(AFIO_PCFR1_PA12_REMAP, DISABLE);
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(interruptPin, INPUT_PULLUP);
  attachInterrupt(interruptPin,GPIO_Mode_IPU,blink,EXTI_Mode_Interrupt, EXTI_Trigger_Falling);
  digitalWrite(ledPin, HIGH);
  delay(1000);
  digitalWrite(ledPin, LOW);
  Serial.println("sleeping...");
  //__WFI();
  PWR_EnterSTANDBYMode(PWR_STANDBYEntry_WFE);
  //detachInterrupt(interruptPin);
  //Serial.printf("SystemClk:%d\r\n",SystemCoreClock);
  

  //TIM1_PWMOut_Init( 100, 480-1, 50 );
}

void loop() {
  Serial.println("waked up");
  for (int brightness = 0; brightness < 255; brightness++) {
    TIM1_PWMOut_Init( 100, 480-1, brightness );
    //analogWrite(ledPin, brightness);
    delay(2);
  }
  // fade the LED on thisPin from brightest to off:
  for (int brightness = 255; brightness >= 0; brightness--) {
    TIM1_PWMOut_Init( 100, 480-1, brightness );
    //analogWrite(ledPin, brightness);
    delay(2);
  }
  delay(100);


  //digitalWrite(ledPin, state);
}

void blink() {
  if((long)(millis() - last_millis) >= debouncing_time) {
    state = !state;
    last_millis = millis();
  }
}
void EXTI7_0_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

/*********************************************************************
 * @fn      EXTI0_IRQHandler
 *
 * @brief   This function handles EXTI0 Handler.
 *
 * @return  none
 */
void EXTI7_0_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line0)!=RESET)
    {
        printf("EXTI0 Wake_up\r\n");
        EXTI_ClearITPendingBit(EXTI_Line0);     /* Clear Flag */
    }
}
