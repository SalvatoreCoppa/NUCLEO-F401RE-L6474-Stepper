/**
  ******************************************************************************
  * @file    Multi/Examples/MotionControl/IHM01A1_ExampleFor1Motor/Src/main.c 
  * @author  IPC Rennes
  * @version V1.10.0
  * @date    March 16th, 2018
  * @brief   This example shows how to use 1 IHM01A1 expansion board
* ==============================================================================
  * MODIFICHE AL CODICE ORIGINALE:
  * ==============================================================================
  * @author  Salvatore Coppa
  * @date    20 Nov 2025
  * @brief   Implementazione controllo interattivo via UART per esame di
  * Hardware-Software Co-design of Embedded Controllers.
  * - Sostituita la sequenza automatica con controllo manuale da tastiera.
  * - Aggiunta gestione dinamica Microstepping/Full-Step con adattamento velocità.
  * - Implementata logica di posizionamento tramite angolo (Gradi -> Passi).
  * - Aggiunta interfaccia utente su terminale seriale.
  * ==============================================================================
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT(c) 2017 STMicroelectronics</center></h2>
  *
  * Redistribution and use in source and binary forms, with or without modification,
  * are permitted provided that the following conditions are met:
  *   1. Redistributions of source code must retain the above copyright notice,
  *      this list of conditions and the following disclaimer.
  *   2. Redistributions in binary form must reproduce the above copyright notice,
  *      this list of conditions and the following disclaimer in the documentation
  *      and/or other materials provided with the distribution.
  *   3. Neither the name of STMicroelectronics nor the names of its contributors
  *      may be used to endorse or promote products derived from this software
  *      without specific prior written permission.
  *
  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
  * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
  * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <string.h>
#include <stdlib.h> // Necessario per atoi()
/** @defgroup IHM01A1_Example_for_1_motor_device
  * @{
  */ 

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
 static volatile uint16_t gLastError;
 UART_HandleTypeDef huart2;

L6474_Init_t gL6474InitParams =
{
    160,                               /// Acceleration rate in step/s2. Range: (0..+inf).
    160,                               /// Deceleration rate in step/s2. Range: (0..+inf). 
    1600,                              /// Maximum speed in step/s. Range: (30..10000].
    800,                               ///Minimum speed in step/s. Range: [30..10000).
    250,                               ///Torque regulation current in mA. (TVAL register) Range: 31.25mA to 4000mA.
    750,                               ///Overcurrent threshold (OCD_TH register). Range: 375mA to 6000mA.
    L6474_CONFIG_OC_SD_ENABLE,         ///Overcurrent shutwdown (OC_SD field of CONFIG register). 
    L6474_CONFIG_EN_TQREG_TVAL_USED,   /// Torque regulation method (EN_TQREG field of CONFIG register).
    L6474_STEP_SEL_1_16,               /// Step selection (STEP_SEL field of STEP_MODE register).
    L6474_SYNC_SEL_1_2,                /// Sync selection (SYNC_SEL field of STEP_MODE register).
    L6474_FAST_STEP_12us,              /// Fall time value (T_FAST field of T_FAST register). Range: 2us to 32us.
    L6474_TOFF_FAST_8us,               /// Maximum fast decay time (T_OFF field of T_FAST register). Range: 2us to 32us.
    3,                                 /// Minimum ON time in us (TON_MIN register). Range: 0.5us to 64us.
    21,                                /// Minimum OFF time in us (TOFF_MIN register). Range: 0.5us to 64us.
    L6474_CONFIG_TOFF_044us,           /// Target Swicthing Period (field TOFF of CONFIG register).
    L6474_CONFIG_SR_320V_us,           /// Slew rate (POW_SR field of CONFIG register).
    L6474_CONFIG_INT_16MHZ,            /// Clock setting (OSC_CLK_SEL field of CONFIG register).
    (L6474_ALARM_EN_OVERCURRENT      |
     L6474_ALARM_EN_THERMAL_SHUTDOWN |
     L6474_ALARM_EN_THERMAL_WARNING  |
     L6474_ALARM_EN_UNDERVOLTAGE     |
     L6474_ALARM_EN_SW_TURN_ON       |
     L6474_ALARM_EN_WRONG_NPERF_CMD)    /// Alarm (ALARM_EN register).
};


/* Private function prototypes -----------------------------------------------*/
static void MyFlagInterruptHandler(void);
static void MX_USART2_UART_Init(void);

/* Private functions ---------------------------------------------------------*/


/* Funzione per leggere un numero intero dalla seriale */
int Serial_ReadNumber(void)
{
    char buffer[10];
    uint8_t idx = 0;
    uint8_t rxTmp = 0;

    /* Pulisce il buffer */
    memset(buffer, 0, 10);

    while(1)
    {
        /* Aspetta un carattere */
        if (HAL_UART_Receive(&huart2, &rxTmp, 1, HAL_MAX_DELAY) == HAL_OK)
        {
            /* Se premo INVIO (\r), finisco la lettura */
            if (rxTmp == '\r' || rxTmp == '\n')
            {
                break;
            }

            /* Se è un numero, lo aggiungo al buffer e lo mostro a video (echo) */
            if ((rxTmp >= '0' && rxTmp <= '9') || rxTmp == '-')
            {
                if (idx < 9)
                {
                    buffer[idx++] = rxTmp;
                    HAL_UART_Transmit(&huart2, &rxTmp, 1, 100); // Echo
                }
            }
        }
    }

    /* Converte la stringa in numero intero */
    return atoi(buffer);
}


/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
  uint8_t rxChar = 0; // Variabile per salvare il tasto premuto

  /* Variabile per tracciare i passi per giro (Default 1/16 = 3200) */
    int stepsPerRev = 3200;
    int angleInput = 0;
    int stepsToMove = 0;

  /* Inizializzazione base STM32 */
  HAL_Init();
  SystemClock_Config();
  
  /* Inizializzazione seriale (USB) */
  MX_USART2_UART_Init();

  /* Inizializzazione motore (BSP) */
  BSP_MotorControl_SetNbDevices(BSP_MOTOR_CONTROL_BOARD_ID_L6474, 1);
  BSP_MotorControl_Init(BSP_MOTOR_CONTROL_BOARD_ID_L6474, NULL);
  
  /* Collegamento degli interrupt di errore e flag */
  BSP_MotorControl_AttachFlagInterrupt(MyFlagInterruptHandler);
  BSP_MotorControl_AttachErrorHandler(Error_Handler);

  /* Impostazione parametri di sicurezza iniziali */
  BSP_MotorControl_SetMaxSpeed(0, 2000);      // Velocità max
  BSP_MotorControl_SetAcceleration(0, 480);   // Accelerazione
  BSP_MotorControl_SetDeceleration(0, 480);   // Decelerazione

  /* Inizio trasmissione */
  char *msg = "\033[2J\033[H"
                  "========================================\r\n"
                  "      CONTROLLO MOTORE STEPPER L6474    \r\n"
                  "========================================\r\n"
                  " COMANDI MOVIMENTO:\r\n"
                  "  [A] : Ruota Avanti (Forward)\r\n"
                  "  [D] : Ruota Indietro (Backward)\r\n"
		  	  	  "  [G] : Vai a un Angolo (Gradi)\r\n"
                  "  [S] : Stop Dolce (Soft Stop)\r\n"
                  "  [H] : Stop Immediato (Hard Stop)\r\n"
                  "----------------------------------------\r\n"
                  " CONFIGURAZIONE PASSO:\r\n"
                  "  [M] : Microstepping 1/16 (Fluido)\r\n"
                  "  [F] : Full Step (Coppia Max)\r\n"
                  "========================================\r\n"
                  "\r\n"
                  " -> In attesa di comando:\n\r";
    HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
  /* === CICLO INFINITO === */
  while(1)
  {
    /* Controlla se è arrivato un carattere dalla seriale (Timeout 1ms per non bloccare) */
    if (HAL_UART_Receive(&huart2, &rxChar, 1, 1) == HAL_OK)
    {
      switch (rxChar)
      {
       /* COMANDI DI MOVIMENTO */
        case 'a': // Tasto 'a' o 'A' -> AVANTI
        case 'A':
             /* Run: gira finché non lo fermi */
        	 msg = "Hai selezionato: Avanti!\n\r";
             HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
             BSP_MotorControl_Run(0, FORWARD);
             break;

        case 'd': // Tasto 'd' o 'D' -> INDIETRO
        case 'D':
       	    msg = "Hai selezionato: Indietro!\n\r";
            HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
             BSP_MotorControl_Run(0, BACKWARD);
             break;

        case 's': // Tasto 's' o 'S' -> STOP DOLCE
        case 'S':
             /* SoftStop: decelera fino a fermarsi */
       	    msg = "Hai selezionato: Stop dolce!\n\r";
            HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
             BSP_MotorControl_SoftStop(0);
             BSP_MotorControl_WaitWhileActive(0); // Aspetta che sia fermo
             break;

        case 'h': // Tasto 'h' -> STOP IMMEDIATO
        case 'H':
             /* HardStop: Inchioda il motore */
       	    msg = "Hai selezionato: Stop immediato!\n\r";
            HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
             BSP_MotorControl_HardStop(0);
             break;

        case 'g': // Tasto 'g' -> GO ANGLE
		case 'G':
			 msg = "\r\nInserisci gradi (es. 90, 360, -45) e premi INVIO: ";
			 HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);

			 /* 1. Leggiamo il numero scritto dall'utente */
			 angleInput = Serial_ReadNumber();

			 /* 2. Calcolo dei passi equivalenti: (Angolo * PassiGiro) / 360 */
			 /* Si usa float per precisione nel calcolo intermedio */
			 stepsToMove = (int)((float)angleInput * (float)stepsPerRev / 360.0f);

			 /* 3. Gestione direzione in base al segno */
			 if (stepsToMove >= 0) {
				 msg = "\r\nMuovo in AVANTI...\r\n";
				 HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
				 BSP_MotorControl_Move(0, FORWARD, stepsToMove);
			 } else {
				 msg = "\r\nMuovo INDIETRO...\r\n";
				 HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
				 BSP_MotorControl_Move(0, BACKWARD, -stepsToMove); // Passiamo il numero positivo
			 }
			 break;

		/* COMANDO DI MODALITA' PASSO */

		 case 'f': // FULL STEP
		 case 'F':
			  /* 1. Fermiamo il motore per sicurezza prima di cambiare modalità */
			  BSP_MotorControl_HardStop(0);
			  BSP_MotorControl_WaitWhileActive(0);

			  /* 2. Impostiamo la modalità FULL STEP */
			  BSP_MotorControl_SelectStepMode(0, STEP_MODE_FULL);

			  /* 3. Aggiorniamo la velocità (Più basse per il Full Step) */
			  /* In Full Step, 100 step/s sono veloci quanto 1600 microstep/s */
			  BSP_MotorControl_SetMaxSpeed(0, 200);
			  BSP_MotorControl_SetMinSpeed(0, 100);
			  BSP_MotorControl_SetAcceleration(0, 100);
			  BSP_MotorControl_SetDeceleration(0, 100);

			  msg = "Hai selezionato: Modalità FULL STEP\n\r";
			  HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);

			  /* Aggiorniamo il moltiplicatore: 1 giro = 200 passi in Full Step */
			  stepsPerRev = 200; //
			  break;

		 case 'm': // MICROSTEPPING (1/16)
		 case 'M':
			  /* 1. Fermiamo il motore */
			  BSP_MotorControl_HardStop(0);
			  BSP_MotorControl_WaitWhileActive(0);

			  /* 2. Impostiamo la modalità 1/16 STEP */
			  BSP_MotorControl_SelectStepMode(0, STEP_MODE_1_16);

			  /* 3. Aggiorniamo la velocità (Più alte per il Microstepping) */
			  /* Moltiplichiamo circa x16 per mantenere la stessa velocità fisica */
			  BSP_MotorControl_SetMaxSpeed(0, 2000);
			  BSP_MotorControl_SetMinSpeed(0, 800);
			  BSP_MotorControl_SetAcceleration(0, 480);
			  BSP_MotorControl_SetDeceleration(0, 480);

			  msg = "Hai selezionato: Modalità 1/16 MICROSTEP\n\r";
			  HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);

			  /* Aggiorniamo il moltiplicatore: 1 giro = 200*16 = 3200 passi in 1/16 Step */
			  stepsPerRev = 3200;
			  break;
      }
    }
  }
}


/* Funzione per configurare la UART2 a 115200 baud */
static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler(0);
  }
}

/**
  * @brief  This function is the User handler for the flag interrupt
  * @param  None
  * @retval None
  */
void MyFlagInterruptHandler(void)
{
  /* Get the value of the status register via the L6474 command GET_STATUS */
  uint16_t statusRegister = BSP_MotorControl_CmdGetStatus(0);
  
  /* Check HIZ flag: if set, power brigdes are disabled */
  if ((statusRegister & L6474_STATUS_HIZ) == L6474_STATUS_HIZ)
  {
    // HIZ state
    // Action to be customized            
  }

  /* Check direction bit */
  if ((statusRegister & L6474_STATUS_DIR) == L6474_STATUS_DIR)
  {
    // Forward direction is set
    // Action to be customized            
  }  
  else
  {
    // Backward direction is set
    // Action to be customized            
  }  

  /* Check NOTPERF_CMD flag: if set, the command received by SPI can't be performed */
  /* This often occures when a command is sent to the L6474 */
  /* while it is in HIZ state */
  if ((statusRegister & L6474_STATUS_NOTPERF_CMD) == L6474_STATUS_NOTPERF_CMD)
  {
      // Command received by SPI can't be performed
     // Action to be customized            
  }  

  /* Check WRONG_CMD flag: if set, the command does not exist */
  if ((statusRegister & L6474_STATUS_WRONG_CMD) == L6474_STATUS_WRONG_CMD)
  {
     //command received by SPI does not exist 
     // Action to be customized          
  }  

  /* Check UVLO flag: if not set, there is an undervoltage lock-out */
  if ((statusRegister & L6474_STATUS_UVLO) == 0)
  {
     //undervoltage lock-out 
     // Action to be customized          
  }  

  /* Check TH_WRN flag: if not set, the thermal warning threshold is reached */
  if ((statusRegister & L6474_STATUS_TH_WRN) == 0)
  {
    //thermal warning threshold is reached
    // Action to be customized          
  }    

  /* Check TH_SHD flag: if not set, the thermal shut down threshold is reached */
  if ((statusRegister & L6474_STATUS_TH_SD) == 0)
  {
    //thermal shut down threshold is reached 
    // Action to be customized          
  }    

  /* Check OCD  flag: if not set, there is an overcurrent detection */
  if ((statusRegister & L6474_STATUS_OCD) == 0)
  {
    //overcurrent detection 
    // Action to be customized          
  }      
 
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  error number of the error
  * @retval None
  */
void Error_Handler(uint16_t error)
{
  /* Backup error number */
  gLastError = error;
  
  /* Infinite loop */
  while(1)
  {
  }
}

#ifdef  USE_FULL_ASSERT

/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{ 
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {
  }
}
#endif

/**
  * @}
  */


/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
