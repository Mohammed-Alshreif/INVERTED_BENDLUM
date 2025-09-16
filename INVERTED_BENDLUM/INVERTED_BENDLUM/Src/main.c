/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Mohammed Adel Alshreif
 * @brief          : PID
 ******************************************************************************
 */
#include "stm32_speed_DRIVER.h"
#include "STM32_TIMERS_DRIVER.h"
#include "stm32f103c6_USART_SRIVER.h"
#include "math.h"
//===================================
#define clk 36000000
#define max_position 20000

//=============-PID-=================
float kp=650,kd=100,ki=.59;
float prev_error,error,pid_d,integral;
long pid_read;
long integral_max=max_position;
int pid_res;
long current_position = 0;
long steps_to_move;
//===================================
long PID (long target_position,long actual_position);//pid function
void intA();// Encoder ISR function
void stepper_motor_move(long position,long pid);
//===================================
uint32_t Motor_POSETION ;
//===================================
int X=0;

uint8_t PIN_B_statuse =0;

char text[50]={0};
//==================================
uint32_t system_tick=0;
uint32_t pos=0;
uint64_t tecs;
int main(void)
{
	//*******************************************************
	//=====================SYSTEM INIT ======================
	//*******************************************************
	MCAL_speed_init(CLK_SORC_IN_CLK8MHz, mood_FAST_MOOD_36MHzCORE);//speed of CPU to 36MHz
	USART_INIT(USART1, mode_RX_TX_ENABLE, word_length_8, stop_bits_1, baud_rate_9600, parity_none,clk);
	EXTI(GPIOA,pin4,EXTI_Trigger_RisingAndFalling,intA);// INIT external interrupt to encoder
	pinmode(GPIOB, pin11, GPIO_MODE_OUTPUT_push_pull_Speed2);
	PWM(TIM3, CH_3, 500, 10, clk);
	pinmode(GPIOB, pin10, GPIO_MODE_OUTPUT_push_pull_Speed2);
	//*******************************************************
	//===================== WHILE ===========================
	//*******************************************************

	while(1){
		pid_read=PID(0,X);
		if(X>100||X<-100){
			pinwrite(GPIOB, pin11,LOW);
			//stepper_motor_steps_STOP();
		}
		else{
			if(pid_read>1){//right control
				pinwrite(GPIOB, pin11,HIGH);
				pinwrite(GPIOB, pin10, direction_clk);
				Stepper_PWM_run(TIM3, CH_3, 500, 5+pid_read, clk);
				//stepper_motor_move(pos,pid_read);
				//stepper_motor_steps(CH_3,GPIOB,pin10 ,2000, 50,(pid_read+1200),direction_clk, clk);
			}
			else if (pid_read<-1) {
				pinwrite(GPIOB, pin11,HIGH);
				//pinmode(GPIOB, pin10, GPIO_MODE_OUTPUT_push_pull_Speed2);
				pinwrite(GPIOB, pin10, direction_unticlk);
				Stepper_PWM_run(TIM3, CH_3, 500, 5-pid_read, clk);
				//stepper_motor_move(-pos,-pid_read);
				//stepper_motor_steps(CH_3,GPIOB,pin10 ,2000, 50,(-pid_read+1200),direction_unticlk, clk);
			}
			else{//stop range
				//	stepper_motor_steps_STOP();
				pinwrite(GPIOB, pin11,LOW);

			}
		}

		//stepper_motor_move(500,0);
		//	delay(500, U_ms, clk);
		//	stepper_motor_move(-500,0);
		//delay(1, U_ms, clk);

		//analysis
		//*******************************************************
		//==================-SEND_ANALYSIS- =====================
		//*******************************************************
		//		if(system_tick>2000){
		//			sprintf(text, "%d,%d\n", X, 0);
		//			USART_SEND_STRING(USART1, text);
		//			system_tick=0;
		//		}
		//		system_tick++;
		//		delay(3, U_ms, clk);
		//===========================================================

	}
}



//*******************************************************
//===================== -PID- ===========================
//*******************************************************
long PID (long target_position,long actual_position){

	error = target_position - actual_position;
	pid_d =error - prev_error;
	integral+=error;
	if (integral > integral_max) integral = integral_max;
	if (integral < -integral_max) integral = -integral_max;
	pid_res =error * kp + pid_d * kd+integral*ki;

	if(pid_res<-max_position){
		pid_res=-max_position;
	}

	if(pid_res>max_position){
		pid_res=max_position;
	}

	prev_error=error;
	return pid_res ;
}


//*******************************************************
//===================== encoder ISR =====================
//*******************************************************
void intA(){
	if((GPIOA->GPIOx_IDR>>pin4)&1){
		PIN_B_statuse=(GPIOA->GPIOx_IDR>>pin5)&1;
	}
	else{
		if(((GPIOA->GPIOx_IDR>>pin5)&1)!=PIN_B_statuse){
			switch (PIN_B_statuse) {
			case 0:
				++X;
				break;
			case 1:
				--X;
				break;

			}
		}else{
			//Ignore
		}


	}

}
//*******************************************************
//===================== Stepper motor move===============
//*******************************************************
void stepper_motor_move(long position,long pid){
	steps_to_move =position - current_position;
	if(steps_to_move>0){
		//stepper_motor_steps(CH_3,GPIOB,pin10 ,steps_to_move, 50,(100+pid),direction_clk, clk);
		pinmode(GPIOB, pin10, GPIO_MODE_OUTPUT_push_pull_Speed2);
		pinwrite(GPIOB, pin10, direction_clk);
		PWM(TIM3, CH_3, 500, 100+pid, clk);
	}else if(steps_to_move<0) {
		pinmode(GPIOB, pin10, GPIO_MODE_OUTPUT_push_pull_Speed2);
		pinwrite(GPIOB, pin10, direction_unticlk);
		PWM(TIM3, CH_3, 500, 100+pid, clk);
		//	stepper_motor_steps(CH_3,GPIOB,pin10 ,-steps_to_move, 50, (100+pid),direction_unticlk, clk);
	}else{
		stepper_motor_steps_STOP();
	}

	current_position = position;

}
