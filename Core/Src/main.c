/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "fdcan.h"
#include "spi.h"
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_gpio.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdint.h>

#include <time.h>
#include "cellboard-conf.h"
#include "cellboard-def.h"
#include "cellboard-fsm-api.h"
#include "cellboard-tasks-api.h"
#include "cellboard-watchdogs-api.h"
#include "stm32g4xx_it.h"
#include "post.h"
#include "eagletrt.h"

#include "temp-api.h"
#include "discharge-temp-api.h"
#include "volt-api.h"
#include "can-communication.h"
#include "can-communication-router-api.h"
#include "serializer-tasks-api.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void system_reset(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#ifdef CONF_DEMO_ENABLE

// True if all the cells are discharging (toggled with the 'b' key)
EAGLETRT_STATIC bool discharge_all = false;

EAGLETRT_STATIC void demo() {
    // Put the cursor the start of the terminal
    usart_log("\033[H");

    time_t build_time = can_generation_time;
    constexpr size_t build_time_str_size = 30U;

    struct tm *tm_info = gmtime(&build_time);
    char build_time_str[build_time_str_size];
    strftime(build_time_str, sizeof(build_time_str), "%Y-%m-%d %H:%M:%S", tm_info);

    // Versioning info
    usart_log("                  --- BMS MANAGER DEMO ---\r\n");
    usart_log("Canlib version: ");
    usart_log(build_time_str);
    usart_log("\r\n");
    usart_log("Status: %s\r\n", cellboard_fsm_api_get_state_name(cellboard_fsm_api_get_state()));
    usart_log("Cellboard ID: %d\r\n", gpio_get_cellboard_id());
    usart_log("Compilation date: %s %s\r\n", __DATE__, __TIME__);

    // Display cells voltages
    const cells_volt *const volt_values = volt_api_get_values();
    const size_t volt_cols = 6U;

    usart_log("                  --- VOLTAGE VALUES ---\r\n");
    usart_log("   ");
    for (size_t i = 0U; i < volt_cols; ++i) {
        usart_log("%5d  ", i + 1);
    }
    usart_log("\r\n");

    for (size_t i = 0U; i < CELLBOARD_SEGMENT_SERIES_COUNT / volt_cols; ++i) {
        usart_log("%3d", i * volt_cols);
        for (size_t j = 0U; j < volt_cols; ++j) {
            const size_t index = (i * volt_cols) + j;
            usart_log("%5.02f V", (*volt_values)[index]);
        }
        usart_log("\r\n");
    }
    usart_log("\r\n\r\n");

    // Display cells temperatures
    const cells_temp *const temp_values = temp_api_get_values();
    const size_t temp_cols = 6U;

    usart_log("                  --- TEMPERATURE VALUES ---\r\n");
    usart_log("   ");
    for (size_t i = 0U; i < temp_cols; ++i) {
        usart_log("%6d   ", i + 1);
    }
    usart_log("\r\n");
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT / temp_cols; ++i) {
        usart_log("%3d", i * temp_cols);
        for (size_t j = 0U; j < temp_cols; ++j) {
            const size_t index = (i * temp_cols) + j;
            usart_log("%6.02f °C", (*temp_values)[index]);
        }
        usart_log("\r\n");
    }
    usart_log("\r\n\r\n");

    // Display discharge temperatures
    const discharge_temp *discharge_temp_values = discharge_temp_api_get_values();

    usart_log("                  --- DISCHARGE TEMP VALUES ---\r\n");
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_DISCHARGE_TEMP_COUNT; ++i) {
        usart_log("%7.02f °C", (*discharge_temp_values)[i]);
    }
    usart_log("\r\n\r\n");

    // Min Max voltage
    const volt v_min = volt_api_get_min();
    const volt v_max = volt_api_get_max();
    usart_log("                  --- VOLTAGE INFO ---\r\n");
    usart_log("Min: %.3f V\r\n", v_min);
    usart_log("Max: %.3f V\r\n", v_max);
    usart_log("Delta: %.3f V\r\n", v_max - v_min);
    usart_log("\r\n\r\n");

    // Min Max temperature
    const celsius t_min = temp_api_get_min();
    const celsius t_max = temp_api_get_max();
    usart_log("                  --- TEMPERATURE INFO ---\r\n");
    usart_log("Min: %.3f °C\r\n", t_min);
    usart_log("Max: %.3f °C\r\n", t_max);
    usart_log("\r\n\r\n");

    // Display open wire status
    usart_log("                  --- OPEN WIRE STATUS ---\r\n");

    constexpr size_t size = CELLBOARD_SEGMENT_SERIES_COUNT + 1;
    bit_flag32 open_wire_code = bms_manager_api_check_open_wire();
    usart_log("Open wire detected: %s\r\n", open_wire_code == 0U ? "NO " : "YES");
    usart_log("Cells with open wire: ");
    for (size_t i = 0U; i < size; ++i) {
        if (EAGLETRT_API_BIT_GET(open_wire_code, i)) {
            usart_log("%d  ", i);
        } else {
            usart_log("-  ");
        }
    }
    usart_log("\r\n");

#ifdef CONF_DEMO_DISCHARGE_ENABLE
    // Test discharge circuitry
    static bit_flag32 cells = 1U;
    static uint8_t cell_index = 0U;
    static uint32_t tick = 0U;
    constexpr uint32_t discharge_update_interval = 250;
    // Do not override the discharge of all the cells
    if (!discharge_all && HAL_GetTick() - tick >= discharge_update_interval) {
        cell_index = (cell_index + 1) % CELLBOARD_SEGMENT_SERIES_COUNT;
        usart_log("Discharging cell: %d\r\n", cell_index);
        bms_manager_api_set_discharge_cells(cells);
        constexpr uint32_t cells_bit_mask = 0xFFFFFF;
        cells = (cells << 1U) & cells_bit_mask;
        if (cells == 0U) {
            cells = 1U;
        }
        tick = HAL_GetTick();
    }
#endif // CONF_DEMO_DISCHARGE_ENABLE
}

#endif // CONF_DEMO_ENABLE

#ifdef CONF_MANUAL_DISCHARGE_ENABLE

void cli_discharge(bool echo) {
    static char str[64];
    static uint8_t str_i = 0U;

    char c = usart_read(echo);
    if (c != '\0') {
        str[str_i++] = c;
    }

    if (c == '\r') {
        bit_flag32 bits = 0U;
        // parse bitmap of cells
        for (size_t i = 0; str[i] != '\r'; i++) {
            if (str[i] == '0' || str[i] == '1') {
                bits = EAGLETRT_API_BIT_SET_IF(bits, i, (str[i] - '0'));
            }
        }
        bms_manager_api_set_discharge_cells(bits);
        memset(str, 0, sizeof(str));
        str_i = 0U;
    }
}

#endif // CONF_MANUAL_DISCHARGE_ENABLE

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void) {

    /* USER CODE BEGIN 1 */

    /* USER CODE END 1 */

    /* MCU Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* Configure the system clock */
    SystemClock_Config();

    /* USER CODE BEGIN SysInit */

    /* USER CODE END SysInit */

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_ADC2_Init();
    MX_FDCAN1_Init();
    MX_SPI3_Init();
    MX_USART2_UART_Init();
    MX_TIM6_Init();
    MX_TIM7_Init();
    MX_TIM2_Init();
    /* USER CODE BEGIN 2 */

#ifdef CONF_DEMO_ENABLE
    // Clear the screen
    usart_log("\033[2J");
#endif // CONF_DEMO_ENABLE

    // Prepare data for the POST procedure
    struct PostInitData init_data = {
        .can_networks = {
            [CAN_COMMUNICATION_NETWORK_BMS] = {
                .send = fdcan_send_bms,
                .on_receive = can_communication_router_api_receive_bms,
                .cs_enter = __disable_irq,
                .cs_exit = __enable_irq,
            } },
        .system_reset = system_reset,
        .get_tick = HAL_GetTick,
        .cs_enter = it_cs_enter,
        .cs_exit = it_cs_exit,
        .spi_send = spi_send,
        .spi_send_receive = spi_send_and_receive,
        .led_set = gpio_led_set_state,
        .led_toggle = gpio_led_toggle_state,
        .gpio_set_address = gpio_set_mux_address,
        .adc_start = adc_temperature_start_conversion
    };

    // Read the cellboard ID from the ADC
    init_data.id = gpio_get_cellboard_id();

    HAL_Delay(7 * init_data.id);

    usart_log("Starting main application\r\n");

    // The INIT state runs the POST, which also initializes the tasks that will run the FSM in the main loop
    EAGLETRT_API_UNUSED(cellboard_fsm_api_init());
    EAGLETRT_API_UNUSED(cellboard_fsm_api_run(&init_data));

    usart_log("POST procedure completed, entering main loop\r\n");
    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */

    enum CellboardFsmState last_fsm_state = cellboard_fsm_api_get_state();

    // uint32_t tick = 0;
    while (1) {
        // The watchdogs are checked after the tasks that restart them
        EAGLETRT_API_UNUSED(cellboard_tasks_api_routine());
        EAGLETRT_API_UNUSED(cellboard_watchdogs_api_routine());
        EAGLETRT_API_UNUSED(serializer_tasks_api_routine());

        const enum CellboardFsmState fsm_state = cellboard_fsm_api_get_state();
        if (last_fsm_state != fsm_state) {
            usart_log("FSM state changed: %s -> %s\r\n", cellboard_fsm_api_get_state_name(last_fsm_state), cellboard_fsm_api_get_state_name(fsm_state));
            last_fsm_state = fsm_state;
        }

        HAL_GPIO_WritePin(LED_USER_GPIO_Port, LED_USER_Pin, fsm_state == CELLBOARD_FSM_STATE_FATAL);

#ifdef CONF_MANUAL_DISCHARGE_ENABLE
        cli_discharge(true);
#endif // CONF_MANUAL_DISCHARGE_ENABLE

#ifdef CONF_DEMO_ENABLE
        static uint32_t demo_tick = 0;
        if (HAL_GetTick() - demo_tick >= 50) {
            // Enable or disable demo
            EAGLETRT_STATIC bool run_demo = false;
            const char key = usart_read(false);
            if (key == 'd') {
                // Prevent a cell from continuous discharge after the demo is stopped
                if (run_demo && !discharge_all) {
                    bms_manager_api_set_discharge_cells(0U);
                }
                run_demo = !run_demo;
            } else if (key == 'b' || key == 'B') {
                // Enable or disable the discharge of all the cells
                discharge_all = !discharge_all;
                constexpr bit_flag32 all_cells_bit_mask = 0xFFFFFF;
                bms_manager_api_set_discharge_cells(discharge_all ? all_cells_bit_mask : 0U);
            }

            // Run the demo
            EAGLETRT_STATIC uint32_t tick = 0U;
            constexpr uint32_t demo_run_interval = 250;
            if (run_demo && HAL_GetTick() - tick >= demo_run_interval) {
                demo();
                tick = HAL_GetTick();
            }
        }
#endif // CONF_DEMO_ENABLE

        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
        /*
     * while(1) {
     *     fetenderi = HIGH;
     *     bccanti = HIGH;
     * }
     *
     * */
    }
    /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
    RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };

    /** Configure the main internal regulator output voltage
  */
    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

    /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
    RCC_OscInitStruct.PLL.PLLN = 85;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV4;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
  */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        Error_Handler();
    }
}

/* USER CODE BEGIN 4 */

void system_reset(void) {
    HAL_NVIC_SystemReset();
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void) {
    /* USER CODE BEGIN Error_Handler_Debug */

    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
    while (1) {
    }

    /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line) {
    /* USER CODE BEGIN 6 */

    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
