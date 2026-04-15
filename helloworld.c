#include <stdio.h>
#include <string.h> // for memset
#include "platform.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xil_types.h"
#include "xil_assert.h"
#include "xuartps_hw.h"
#include "xgpiops.h"
#include "xscugic.h"
#include "xplatform_info.h"
#include "xil_exception.h"
#include "sleep.h"

// ==========================================
// 1. 常量定义 (Constant Definitions)
// ==========================================
#define UART_BASEADDR       XPAR_XUARTPS_0_BASEADDR
#define UART_CLOCK_HZ       XPAR_XUARTPS_0_CLOCK_HZ
#define TEST_BUFFER_SIZE    256
#define CHAR_ENTER          0x0a
#define CHAR_ESC            0x1b
#define CHAR_A              0x41

#define GPIO_DEVICE_ID      XPAR_XGPIOPS_0_DEVICE_ID
#define INTC_DEVICE_ID      XPAR_SCUGIC_SINGLE_DEVICE_ID
#define GPIO_INTERRUPT_ID   XPAR_XGPIOPS_0_INTR
#define GPIO_BANK           XGPIOPS_BANK0  /* Bank 0 of the GPIO Device */

// ==========================================
// 2. 全局变量 (Global Variables)
// ==========================================
static XGpioPs Gpio; /* The Instance of the GPIO Driver */
static XScuGic Intc; /* The Instance of the Interrupt Controller Driver */

/* ARM input GPIOs (Morse decoder output GPIOs) 
 * 接收来自FPGA的完成标志和字母信号 */
u32 clk_out = 0 + 54;
u32 letter[3] = {1 + 54, 2 + 54, 3 + 54};
u32 state_probe[3] = {4 + 54, 5 + 54, 6 + 54};

/* ARM output GPIOs (Morse decode input GPIOs) 
 * 控制FPGA时钟、使能和点/划输入信号 */
u32 clk_in = 7 + 54;
u32 enable = 8 + 54;
u32 in_vec[2] = {9 + 54, 10 + 54};


// ==========================================
// 3. 函数声明 (Function Prototypes)
// ==========================================
void rst_decoder (XScuGic *Intc, XGpioPs *Gpio, u16 DeviceId, u16 GpioIntrId);
void call_decoder (u8 RecvBuffer[], u32 n_chars, XGpioPs *Gpio);


// ==========================================
// 4. 主函数 (Main Function)
// ==========================================
int main(void)
{
    init_platform(); // 初始化 ARM 硬件平台
    
    u8 RUNNING;
    u8 RecvChar;
    u8 RecvBuffer[TEST_BUFFER_SIZE] = {0};
    u32 n_chars = 0;
    u32 CntrlRegister;

    // 配置串口通信 (UART) [cite: 2421-2426]
    CntrlRegister = XUartPs_ReadReg(UART_BASEADDR, XUARTPS_CR_OFFSET);
    /* Enable TX and RX for the device */
    XUartPs_WriteReg(UART_BASEADDR, XUARTPS_CR_OFFSET,
                     ((CntrlRegister & ~XUARTPS_CR_EN_DIS_MASK) |
                      XUARTPS_CR_TX_EN | XUARTPS_CR_RX_EN));

    RUNNING = 1;
    
    /* RST the FPGA decoder (系统启动时复位解码器) [cite: 2428]*/
    rst_decoder(&Intc, &Gpio, GPIO_DEVICE_ID, GPIO_INTERRUPT_ID);
    xil_printf("RST FPGA decoder upon start.\n\r");

    while (RUNNING) {
        /* Wait until there is received UART data (等待串口数据接入) [cite: 2436]*/
        while (!XUartPs_IsReceiveData(UART_BASEADDR));
        
        RecvChar = XUartPs_ReadReg(UART_BASEADDR, XUARTPS_FIFO_OFFSET);
        
        /* Finish an UART message, start decoding (当收到结束符 'A' 时开始解码) [cite: 2439]*/
        if (CHAR_A == RecvChar)
        {
            call_decoder(RecvBuffer, n_chars, &Gpio);
            
            /* Clear receive buffer (清空缓存，准备下一次接收) [cite: 2444-2445]*/
            n_chars = 0;
            memset(RecvBuffer, 0, sizeof(RecvBuffer));
            
            /* RST the FPGA decoder [cite: 2447]*/
            rst_decoder(&Intc, &Gpio, GPIO_DEVICE_ID, GPIO_INTERRUPT_ID);
            xil_printf("RST FPGA decoder upon start.\n\r");
        }
        /* Stop arm program (收到 ESC 键时退出) [cite: 2449]*/
        else if (CHAR_ESC == RecvChar)
        {
            RUNNING = 0;
        }
        /* Add the received char to receive buffer (收集 '0', '1', '2' 字符) [cite: 2456]*/
        else if (('0' <= RecvChar) && (RecvChar <= '2'))
        {
            RecvBuffer[n_chars] = RecvChar;
            n_chars++;
        }
    }
    
    cleanup_platform();
    return 0;
}


// ==========================================
// 5. 硬件复位与初始化函数 (rst_decoder)
// ==========================================
void rst_decoder (XScuGic *Intc, XGpioPs *Gpio, u16 DeviceId, u16 GpioIntrId)
{
    XGpioPs_Config *ConfigPtr;
    ConfigPtr = XGpioPs_LookupConfig(DeviceId);
    XGpioPs_CfgInitialize(Gpio, ConfigPtr, ConfigPtr->BaseAddr);

    /* Initialize ARM input GPIOs (设置部分GPIO方向为输入) [cite: 2474]*/
    XGpioPs_SetDirectionPin(Gpio, clk_out, 0);
    for (int i = 0; i < 3; i++)
    {
        XGpioPs_SetDirectionPin(Gpio, letter[i], 0); // Set the direction for the specified pin to be input.
        XGpioPs_SetDirectionPin(Gpio, state_probe[i], 0);
    }

    /* Initialize ARM output GPIOs (设置部分GPIO方向为输出) [cite: 2480]*/
    XGpioPs_SetDirectionPin(Gpio, clk_in, 1); 
    XGpioPs_SetOutputEnablePin(Gpio, clk_in, 1);
    XGpioPs_SetDirectionPin(Gpio, enable, 1);
    XGpioPs_SetOutputEnablePin(Gpio, enable, 1);

    for (int i = 0; i < 2; i++)
    {
        XGpioPs_SetDirectionPin(Gpio, in_vec[i], 1);
        XGpioPs_SetOutputEnablePin(Gpio, in_vec[i], 1);
    }

    /* Initial ARM outputs (all zero) (将所有输出引脚拉低复位) [cite: 2489-2499]*/
    XGpioPs_WritePin(Gpio, clk_in, 0);
    XGpioPs_WritePin(Gpio, enable, 0);
    for (int i = 0; i < 2; i++)
    {
        XGpioPs_WritePin(Gpio, in_vec[i], 0);
    }

    /* Delay 100 microsecond [cite: 2501]*/
    usleep(100);
    return;
}


// ==========================================
// 6. 软硬协同解码驱动函数 (call_decoder)
// ==========================================
void call_decoder(u8 RecvBuffer[], u32 n_chars, XGpioPs *Gpio)
{
    u32 sum;
    u32 base;

    /* Enable decoder [cite: 2512-2517]*/
    XGpioPs_WritePin(Gpio, enable, 1);

    for (int i = 0; i < n_chars; i++)
    {
        /* Translate 0, 1, 2 to gap, dot, dash (电码输入模拟) [cite: 2518]*/
        switch(RecvBuffer[i])
        {
            case '0':
                XGpioPs_WritePin(Gpio, in_vec[1], 0);
                XGpioPs_WritePin(Gpio, in_vec[0], 0);
                break;
            case '1':
                XGpioPs_WritePin(Gpio, in_vec[1], 0);
                XGpioPs_WritePin(Gpio, in_vec[0], 1);
                break;
            case '2':
                XGpioPs_WritePin(Gpio, in_vec[1], 1);
                XGpioPs_WritePin(Gpio, in_vec[0], 0);
                break;
            default:
                xil_printf("wrong input!\n");
                break;
        }

        /* Clocking rise (模拟时钟上升沿) [cite: 2531-2532]*/
        XGpioPs_WritePin(Gpio, clk_in, 1);

        /* Read decoder (读取FPGA的计算反馈结果) [cite: 2535-2537]*/
        if (XGpioPs_ReadPin(Gpio, clk_out) == 1)
        {
            sum = 0;
            base = 1;
            
            // 读取 3-bit 并计算十进制数值 [cite: 2541-2546]
            for (int j = 0; j < 3; j++)
            {
                sum = sum + XGpioPs_ReadPin(Gpio, letter[j]) * base;
                base = base * 2;
            }

            // 将数值翻译成具体的字母 [cite: 2555-2576]
            switch(sum)
            {
                case 0:
                    xil_printf("_");
                    break;
                case 1:
                    xil_printf("E");
                    break;
                case 2:
                    xil_printf("T");
                    break;
                case 3:
                    xil_printf("I");
                    break;
                case 4:
                    xil_printf("A");
                    break;
                case 5:
                    xil_printf("N");
                    break;
                case 6:
                    xil_printf("M");
                    break;
            }
        }

        /* Clocking fall (模拟时钟下降沿) [cite: 2548-2549]*/
        XGpioPs_WritePin(Gpio, clk_in, 0);
    }

    xil_printf("\n");

    /* Disable decoder (传输结束后关闭解码器硬件) [cite: 2551-2552]*/
    XGpioPs_WritePin(Gpio, enable, 0);
    XGpioPs_WritePin(Gpio, clk_in, 1);
    XGpioPs_WritePin(Gpio, clk_in, 0);
    
    return;
}