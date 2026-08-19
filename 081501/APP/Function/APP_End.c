#include "APP_End.h"
#include "APP_Task.h"
#include "APP_Ascll.h"

void End_Task(void)//统一识别并分发Modbus、自定义报文、明文字符串和未知RS485内容
{
    if (RS485_Flag != 0U)//串口收到新的完整数据后才执行协议识别
    {
        if (MD_Task() == 0U)//不是Modbus时继续尝试A5B6十六进制文本自定义报文
        {
            if (bw_jie_xi() == 0U)//不是A5B6自定义报文时继续尝试command明文字符串
            {
                if (ac_jie_xi() == 0U)//不是去年国赛command:开头的明文命令
                {
                    if (md_is_rtu_candidate() == 0U) RS485_Printf("none\r\n");//普通未知内容打印none，疑似Modbus错误帧或非本站请求静默丢弃
                    RS485_Flag = 0U;//释放未知串口数据占用的接收区
                    RS485_Len = 0U;
                }
            }
        }
    }

    BW_Task();//处理已解析的自定义报文以及报警、上报、升级、休眠等周期业务
    AC_Task();//处理已解析的明文字符串并维护连续采集上报
}





