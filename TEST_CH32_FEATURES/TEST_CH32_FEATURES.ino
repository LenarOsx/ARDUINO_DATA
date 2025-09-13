#include "CHButton.h"
#define SYSCLK_FREQ_48MHZ_HSI   48000000
#define powerButtonPin PC4
#define outputOnOffPin PA1 //Ya Asignado en funcion pwm init
bool isPowerOn = false;
CHButton buttonPower(powerButtonPin);
void setup() {
  setSystemClock();
  GPIO_PinRemapConfig(AFIO_PCFR1_PA12_REMAP, DISABLE);
  Serial.begin(115200);
  Serial.println("INICIADO");
  buttonPower.AttachLongPress(powerButtonLongPress);
  pinMode(outputOnOffPin,OUTPUT);
  pinMode(powerButtonPin,INPUT_PULLUP);
  digitalWrite(outputOnOffPin,LOW);
  // put your setup code here, to run once:

}

void loop() {
  // put your main code here, to run repeatedly:
  buttonPower.Tick();
}

void powerButtonLongPress(){
  isPowerOn = !isPowerOn;
  if(isPowerOn){
    Serial.println("Turning on...");
    digitalWrite(outputOnOffPin,HIGH);
    delay(10);
  }
  else{
    Serial.println("Turning off...");
    digitalWrite(outputOnOffPin,LOW);
    delay(10);
    
  }
  // interrupAwake = false;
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
  Delay_Init();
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
static void SetSysClockTo_8MHZ_HSI(void)
{
    /* Flash 0 wait state */
    FLASH->ACTLR &= (uint32_t)((uint32_t)~FLASH_ACTLR_LATENCY);
    FLASH->ACTLR |= (uint32_t)FLASH_ACTLR_LATENCY_0;

    /* HCLK = SYSCLK = APB1 */
    RCC->CFGR0 |= (uint32_t)RCC_HPRE_DIV3;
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