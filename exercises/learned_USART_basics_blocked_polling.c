#include "stm32f4xx.h"
/*Blink different LEDs every 2 button presses
 * cycle 1: Red + green(built-in)
 * cycle2 2: Green + green(built-in)
 * cycle 3: Blue + green(built-in)
 */

uint32_t times_pressed = 0;
uint32_t total_presses = 0;

volatile uint32_t total_time = 0;

void SysTick_Handler(void){
	total_time++;
}


void delay_ms(uint32_t ms){
	volatile uint32_t current_time = total_time;

	while (total_time - current_time < ms){
		//wait
	}
}


void setup_systick(void){

	SysTick->LOAD = 16000U - 1U;
	SysTick->VAL = 0;
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk; //processor clock
	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk; //enable counter
}

void clock_setup(void){
	//Enable Peripheral Clocks: Turn on clock signal
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;			//GPIO A and GPIO C
	(void)RCC->AHB1ENR;			// Dummy read: stalls CPU until the peripheral clock signal finishes propagating across the bus

	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
	(void)RCC->AHB1ENR;

	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;			//System Configuration Controller - used to route GPIO pins to external interrupts
	(void)RCC->APB2ENR;

	RCC->APB1ENR |= RCC_APB1ENR_USART2EN;		//USART clock
	(void)RCC->APB1ENR;
}


void io_setup(void){
	//CONFIGURE P5A to be output (built-in LED)
	GPIOA->MODER |= GPIO_MODER_MODER5_0;
	GPIOA->MODER &= ~GPIO_MODER_MODER5_1;

	//CONFIGURE GPIOC PC1, 2, 3 to be output
	GPIOC->MODER |= GPIO_MODER_MODER1_0 | GPIO_MODER_MODER2_0 | GPIO_MODER_MODER3_0;
	GPIOC->MODER &= ~(GPIO_MODER_MODER1_1 | GPIO_MODER_MODER2_1 | GPIO_MODER_MODER3_1);

	//CONFIGURE GPIOC PC0 to be input
	GPIOC->MODER &= ~(GPIO_MODER_MODER0_0 | GPIO_MODER_MODER0_1);
	GPIOC->PUPDR &= ~(GPIO_PUPDR_PUPD0_0 | GPIO_PUPDR_PUPD0_1); // NO PULL UP NO PULL DOWN

	//CONFIGURE PC13 to be input (user button)
	GPIOC->MODER &= ~(GPIO_MODER_MODER13_0 | GPIO_MODER_MODER13_1);

	//CONFIGURE PA2 and PA3 to be AF
	GPIOA->MODER |= (GPIO_MODER_MODER2_1 | GPIO_MODER_MODER3_1);
	GPIOA->MODER &= ~(GPIO_MODER_MODER2_0 | GPIO_MODER_MODER3_0);

}

void af_setup(void){
	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFRL2_3 | GPIO_AFRL_AFRL3_3);
	GPIOA->AFR[0] |= (GPIO_AFRL_AFRL2_2 | GPIO_AFRL_AFRL2_1 | GPIO_AFRL_AFRL2_0  | GPIO_AFRL_AFRL3_2 | GPIO_AFRL_AFRL3_1 | GPIO_AFRL_AFRL3_0);
}


void USART_setup(void){
	USART2->BRR = 0x8B; //
	USART2->CR1 |= (USART_CR1_UE | USART_CR1_TE | USART_CR1_RE);


}

void startup_state(void){
	GPIOC->ODR &= ~(GPIO_ODR_OD1 | GPIO_ODR_OD2 | GPIO_ODR_OD3);
	GPIOA->ODR &= ~GPIO_ODR_OD5;		//Built-in LED starts is turned off initially
}


void interrupt_setup(void){
	SYSCFG->EXTICR[3] |= SYSCFG_EXTICR4_EXTI13_PC;		//inside the 4th External interrupt configuration register, connect interrupt line to PC13
	EXTI->IMR |= EXTI_IMR_IM13;		//UNMASK INTERRUPT LINE 13
	EXTI->FTSR |= EXTI_FTSR_TR13;	//TRIGGER INTERRUPT ON FALLING EDGE ON THE INPUT LINE i.e falling edge recieved on PC13

	SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI0_PC;
	EXTI->IMR |= EXTI_IMR_IM0;
	EXTI->FTSR |= EXTI_FTSR_TR0;


}


void EXTI15_10_IRQHandler(void){
	if ((EXTI->PR & EXTI_PR_PR13) != 0){
		EXTI->PR = EXTI_PR_PR13;		//Clear the pending bit, bit 13, so its can be triggerd again
		total_presses++;

		GPIOA->ODR ^= GPIO_ODR_OD5;		//Flip the state of the Built-in LED
		if ((GPIOA->ODR & GPIO_ODR_OD5) == GPIO_ODR_OD5){
			times_pressed++;
		}

		if (times_pressed == 1){
			GPIOC->ODR &= ~GPIO_ODR_OD3;
			GPIOC->ODR |= GPIO_ODR_OD1;
		} else if (times_pressed == 2){
			GPIOC->ODR &= ~GPIO_ODR_OD1;
			GPIOC->ODR |= GPIO_ODR_OD2;
		} else {
			GPIOC->ODR &= ~GPIO_ODR_OD2;
			GPIOC->ODR |= GPIO_ODR_OD3;
			times_pressed = 0;
		}

	}
}


void EXTI0_IRQHandler(void){
	if ((EXTI->PR & EXTI_PR_PR0) != 0){

		delay_ms(300);
		EXTI->PR = EXTI_PR_PR0;		//Clear the pending bit, bit 13, so its can be triggerd again
		total_presses++;

		GPIOA->ODR ^= GPIO_ODR_OD5;		//Flip the state of the Built-in LED

		if ((GPIOA->ODR & GPIO_ODR_OD5) == GPIO_ODR_OD5){
			times_pressed++;
		}

		if (times_pressed == 1){
			GPIOC->ODR &= ~GPIO_ODR_OD3;
			GPIOC->ODR |= GPIO_ODR_OD1;
		} else if (times_pressed == 2){
			GPIOC->ODR &= ~GPIO_ODR_OD1;
			GPIOC->ODR |= GPIO_ODR_OD2;
		} else {
			GPIOC->ODR &= ~GPIO_ODR_OD2;
			GPIOC->ODR |= GPIO_ODR_OD3;
			times_pressed = 0;
		}

	}
}

void USART_write_char(char c){

	while((USART2->SR & USART_SR_TXE) == 0 ){
		//wait
	}

	USART2->DR = c;

}

char USART_read_char(void){

	while((USART2->SR & USART_SR_RXNE) == 0){
		//wait
	}

	return USART2->DR;
}

int main(void){

	clock_setup();
	io_setup();
	af_setup();
	USART_setup();
	startup_state();
	interrupt_setup();
	NVIC_EnableIRQ(EXTI15_10_IRQn);		//interrupt handler for interrupt lines 10 to 15
	NVIC_EnableIRQ(EXTI0_IRQn);
	setup_systick();
	NVIC_SetPriority(SysTick_IRQn,0);
	NVIC_SetPriority(EXTI0_IRQn,1);

	char c;
	while(1){
		//nothing
		/*
		USART_write_char('h');
		delay_ms(500);
		USART_write_char('e');
		delay_ms(500);
		USART_write_char('l');
		delay_ms(500);
		USART_write_char('l');
		delay_ms(500);
		USART_write_char('o');
		delay_ms(500);
		USART_write_char('\n');
		USART_write_char('\r');
		delay_ms(500);

		c = USART_read_char();
		USART_write_char(c);

		USART_write_char(USART_read_char());
		USART_write_char('\n');
		USART_write_char('\r');
		*/
		GPIOA->ODR ^= GPIO_ODR_OD5;
		delay_ms(500);
		c = USART_read_char();
		USART_write_char(c);
		if (c == 'r'){
			GPIOC->ODR ^= GPIO_ODR_OD1;
		} else if (c == 'g'){
			GPIOC->ODR ^= GPIO_ODR_OD2;
		} else if (c == 'b'){
			GPIOC->ODR ^= GPIO_ODR_OD3;
		}
		USART_write_char('\n');
		USART_write_char('\r');





	}

	return 0;
}
