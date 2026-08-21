(function () {
    "use strict";

    /*
     * 讲授级补充内容。
     * 这里不替代课程正文，只把教师上课时最需要的“怎么讲、怎么演示、怎么验收”
     * 统一补到每一个页面的末尾。页面通过 body[data-lecture-id] 选择对应课程。
     */
    var guides = {
        overview: {
            title: "讲授指南：先建立一条完整的嵌入式链路",
            lead: "本页不是目录，而是第一堂课的地图。请让学生先看见“电平、时基、驱动、应用、协议、存储”之间的因果关系，再进入具体外设。",
            opening: "开场可以先问学生：按下一个按键，最终让 LED 亮起来，中间到底经过了多少层代码？如果只回答“在 main 里面写一个 if”，就说明还没有建立分层意识。本套课件要追踪的，正是从芯片引脚到可验证功能的完整路径。",
            objectives: [
                "能把一个功能拆成硬件资源、HardWare 底层、APP 运行逻辑和调度入口四层。",
                "能说清 SysTick 为什么是裸机系统的共同时间基准，以及它如何服务按键、调度和超时。",
                "能理解 GPIO、KEY、UART、RS485、ADC/DAC、OLED、Flash、SD/FATFS 等模块之间的依赖顺序。",
                "能用“输入—处理—输出—验收”的方式设计一个小实验，而不是只背 API 名称。"
            ],
            layers: [
                { name: "第一层：先观察现象", talk: "板子上的 LED、按键、电位器、串口线和屏幕都是可观察的边界。授课时先让学生描述现象，再追问哪个寄存器或哪个函数改变了现象。", code: ["按键输入 → GPIO 电平变化", "任务运行 → LED 输出变化", "串口发送 → TX 波形变化", "ADC 采样 → 数字编码变化"], check: "学生能否把“功能现象”改写成至少一个输入、一个处理、一个输出？" },
                { name: "第二层：硬件底层", talk: "HardWare 层只负责时钟、引脚复用、外设参数和原始访问。例如 LED 底层不决定什么时候闪烁，KEY 底层不决定什么叫双击，USART 底层不解析 Modbus。", code: ["HardWare/LED/LED.c", "HardWare/KEY/KEY.c", "HardWare/USART/USART.c", "HardWare/ADC/ADC.c"], check: "学生能否指出一个底层函数应该“初始化什么”，以及“不应该决定什么”？" },
                { name: "第三层：APP 与调度", talk: "APP 层把原始硬件值变成事件、状态和业务动作，再由主循环或调度器按周期调用。这样更换 LED 引脚或串口发送方式时，业务代码不需要一起重写。", code: ["Function/APP_KEY.c", "Function/APP_LED.c", "Function/APP_UART.c", "Function.c → Function_TaskLoop()"], check: "学生能否画出 APP_KEY 产生事件、APP_LED 消费事件的调用方向？" },
                { name: "第四层：验证与排障", talk: "每个模块都要有可重复的验收：看电平、量电压、抓串口、比对时间、读取回读值。没有验收标准的代码，即使能编译，也还不能算完成。", code: ["现象 → 假设 → 测量 → 缩小范围 → 修复 → 回归", "不要同时修改 GPIO、APP 和调度器", "一次只验证一条链路"], check: "学生能否给一个“LED 不亮”的问题列出三个分层检查点？" }
            ],
            demo: [
                "打开工程目录，先定位 User、HardWare、Function、HeaderFiles 四个区域。",
                "从 Function.c 找到系统初始化和任务循环，再沿着一个 LED 任务跳到 APP_LED.c 与 LED.c。",
                "再沿着一个按键事件追踪到 KEY.c、APP_KEY.c，指出原始电平在哪里变成事件。",
                "最后用课程导航按 GPIO → SysTick → 调度器 → KEY/UART → 协议 → ADDA/OLED → 存储的顺序说明学习路线。"
            ],
            troubleshooting: [
                { symptom: "页面内容看起来很多，但学生仍然不知道先讲什么", cause: "只按代码顺序阅读，没有先给出输入、处理、输出和验收主线。", check: "回到本页，要求学生先用一句话说出每门课的输入和输出，再进入代码。" },
                { symptom: "底层文件里出现业务状态机", cause: "把“能访问硬件”和“决定业务行为”混在了同一层。", check: "把初始化、原始读写留在 HardWare，把消抖、事件、协议状态放进 APP 或上层。" },
                { symptom: "多个模块同时修改后问题无法定位", cause: "没有进行最小闭环验证。", check: "一次只打开一个模块，先完成硬件初始化验收，再加入 APP，再接入调度。" }
            ],
            questions: [
                "为什么 APP 层不应该直接改 GPIO 寄存器？",
                "为什么 SysTick、调度器和按键事件必须先于复杂协议学习？",
                "如果 UART 能发送但 OLED 不显示，应该如何按分层顺序排查？",
                "作业：从课程地图中任选一个模块，画出“引脚/外设 → HardWare → APP → 调度 → 现象”的五段链路。"
            ],
            transition: "下一节进入 GD32 工程与项目结构，先把这张地图落到真实目录和构建系统中。"
        },
        "gd32-project": {
            title: "讲授指南：让学生先看懂工程，再开始写代码",
            lead: "工程结构不是文件分类游戏，而是对“谁负责硬件、谁负责业务、谁负责启动”的明确约束。",
            opening: "授课时先不要打开某个函数逐行讲。先让学生在工程树上找出启动文件、芯片库、User、HardWare、Function 和构建配置，再问：如果 LED 初始化失败，应该先看哪一层？通过目录定位建立代码阅读能力。",
            objectives: [
                "认识启动文件、CMSIS/芯片库、User、HardWare、Function 和工程配置的职责。",
                "能解释头文件搜索路径、源文件加入构建和链接脚本之间的关系。",
                "能按 HardWare + APP 的约定新增一个模块，并让 Function.c 只保留初始化与调度框架。",
                "能用编译日志判断“文件未加入工程”“声明缺失”和“链接缺少定义”的区别。"
            ],
            layers: [
                { name: "启动与芯片层", talk: "复位后不是直接进入 main。启动文件设置栈、向量表和复位入口，系统文件负责时钟与芯片基础定义；这一层出错时，应用代码甚至不会运行。", code: ["Reset_Handler → SystemInit() → main()", "startup_gd32f4xx.s", "system_gd32f4xx.c", "gd32f4xx.h"], check: "断点无法进入 main 时，学生是否知道先检查启动文件、时钟和链接配置？" },
                { name: "硬件层", talk: "每个外设目录至少要回答三个问题：用了哪个时钟、哪些引脚、哪个原始访问接口。硬件层输出稳定的初始化函数和原始读写函数。", code: ["HardWare/LED/LED.h + LED.c", "HardWare/KEY/KEY.h + KEY.c", "HardWare/USART/USART.h + USART.c", "HardWare/ADC/ADC.h + ADC.c"], check: "新增模块时，是否能先写出模块目录和 .h/.c 边界？" },
                { name: "应用层", talk: "APP 层把硬件能力组合成用户运行函数，例如 APP_KEY_GetEvent、APP_LED_Task、APP_UART_Send。它可以保存状态，但不应该重新初始化底层 GPIO。", code: ["Function/APP_KEY.c", "Function/APP_LED.c", "Function/APP_UART.c", "Function/Function.c"], check: "如果改变按键消抖策略，是否只需要修改 APP_KEY，而不用修改 KEY.c？" },
                { name: "构建层", talk: "代码写在磁盘上不等于参加编译。要检查源文件是否被工程收集、头文件路径是否正确、宏是否匹配芯片型号，以及链接器是否能找到函数定义。", code: ["源文件 → 编译 → .o", ".o → 链接 → .elf", ".elf → hex/bin → 烧录", "编译成功 ≠ 硬件验收成功"], check: "学生能否区分编译错误、链接错误和运行时错误？" }
            ],
            demo: [
                "在工程树中找到一个现有 APP 文件，确认它的头文件、底层头文件和调用入口。",
                "临时增加一个简单函数声明，观察“只写声明、不提供定义”时链接器报什么错。",
                "把一个 APP 文件从构建列表中移除后重新编译，观察文件存在但函数未定义的差别。",
                "恢复工程配置，输出一张“新增模块清单”：目录、头文件、源文件、初始化入口、运行入口、构建文件。"
            ],
            troubleshooting: [
                { symptom: "头文件找不到", cause: "include 搜索路径或相对路径不正确。", check: "从报错文件位置出发核对目录层级，不要先复制一份同名头文件。" },
                { symptom: "undefined symbol 或函数未定义", cause: "源文件未加入构建，或声明与定义的函数名/参数不一致。", check: "查构建日志中的源文件列表，再核对 .h 与 .c 的函数原型。" },
                { symptom: "代码编译通过但改动没有效果", cause: "烧录的不是当前输出文件，或调试器连接了另一个工程目标。", check: "确认生成时间、目标芯片、烧录文件路径和复位后的版本标记。" }
            ],
            questions: [
                "为什么 .h 文件不能单独让函数运行？",
                "为什么 Function.c 要保持短小，而不是把所有业务都写进去？",
                "作业：为“蜂鸣器模块”设计目录和接口，只写结构，不写实现。"
            ],
            transition: "工程结构明确后，下一节用 SysTick 建立所有周期任务共同使用的 1 ms 时间基准。"
        },
        systick: {
            title: "讲授指南：1 ms 时基是裸机系统的公共语言",
            lead: "把 SysTick 讲成“一个定时器”还不够，要讲清它如何把硬件中断转换成主循环可使用的时间事实。",
            opening: "先问：没有 RTOS，按键如何每 1 ms 检查一次？LED 如何每 500 ms 翻转？任务调度器如何判断某个任务到期？答案不是让每个模块各自忙等，而是由 SysTick 产生统一的系统毫秒计数。",
            objectives: [
                "能说清 SysTick 重载值、计数频率和 1 ms 中断之间的关系。",
                "理解中断服务函数只做短小、确定的工作，业务放在主循环。",
                "能正确使用系统毫秒计数实现非阻塞超时判断。",
                "能解释溢出安全的时间比较方式，而不是用绝对时间相等判断。"
            ],
            layers: [
                { name: "时钟换算", talk: "如果内核时钟为 F_CPU，目标周期为 1 ms，则重载值来自 F_CPU / 1000 - 1。减一是因为计数从重载值递减到 0 后产生事件。", code: ["reload = F_CPU / 1000U - 1U", "SysTick_Config(reload + 1U)", "目标：每 1 ms 进入一次 SysTick_Handler()"], check: "改变系统时钟后，是否重新核对 1 ms 配置，而不是照抄旧重载值？" },
                { name: "中断层", talk: "SysTick_Handler 中更新 volatile 毫秒计数，必要时更新短延时计数。volatile 告诉编译器该变量可能被中断异步修改。", code: ["static volatile uint32_t g_ms_ticks;", "void SysTick_Handler(void)", "g_ms_ticks++;"], check: "为什么计数变量要使用 volatile？为什么不能在中断里刷新 OLED？" },
                { name: "访问层", talk: "APP 或调度器通过 GetTick/毫秒接口读取当前时间，用时间差判断任务是否到期。这样主循环不被 delay 卡住，多个任务可以交错运行。", code: ["now = SysTick_GetMs();", "if ((uint32_t)(now - last) >= period) { ... }", "last = now;"], check: "时间溢出后，差值比较为什么仍然比 now == target 更可靠？" },
                { name: "应用层", talk: "按键采样、LED 闪烁、串口超时和调度器周期都依赖同一个节拍，因此 SysTick 是基础设施，不应该夹带某个具体业务。", code: ["SysTick → APP_KEY_Scan()", "SysTick → Scheduler_Run()", "SysTick → APP_LED_Task()", "不要：SysTick → OLED_Print()"], check: "学生能否列出三个使用时基但不应该放进中断的业务？" }
            ],
            demo: [
                "在 SysTick_Handler 中只维护毫秒计数，在主循环中每 1000 ms 翻转一次 LED。",
                "用示波器或逻辑分析仪观察 GPIO 翻转周期，区分软件设定周期和实际硬件周期。",
                "同时加入一个 100 ms 任务和一个 500 ms 任务，观察主循环没有被阻塞。",
                "把阻塞式 delay 与非阻塞时间差写法对照，让学生指出按键响应为什么会被 delay 拖慢。"
            ],
            troubleshooting: [
                { symptom: "LED 周期明显不准", cause: "系统时钟频率、SysTick 重载值或测量点不一致。", check: "先验证内核时钟，再计算重载值，最后测量 GPIO 翻转。" },
                { symptom: "毫秒计数在主循环中不变化", cause: "变量未声明 volatile、SysTick 中断没有打开或函数名不匹配。", check: "检查中断向量、NVIC、SysTick CTRL 状态和链接到的 Handler。" },
                { symptom: "加入业务后串口丢包或系统卡顿", cause: "在中断里执行了阻塞发送、显示刷新或复杂循环。", check: "把中断改回只记账，使用主循环标志处理业务。" }
            ],
            questions: [
                "1 ms 计数和 1 ms 延时是不是同一件事？",
                "为什么主循环读取中断更新的变量时要关注原子性和 volatile？",
                "作业：不用 delay，设计一个 200 ms 周期任务和一个 1000 ms 周期任务。"
            ],
            transition: "有了统一时基，下一节把多个周期动作组织成一个不阻塞的裸机任务调度器。"
        },
        scheduler: {
            title: "讲授指南：调度器解决的是“什么时候运行”",
            lead: "调度器不是 RTOS 的替代品，而是把若干固定周期函数用统一时间基准组织起来的最小运行框架。",
            opening: "先让学生观察一个把所有代码写进 while(1) 的 main：功能少时能跑，功能一多就无法判断谁阻塞了谁。调度器要做的事情很克制：保存任务、比较到期时间、调用任务；不替 APP 决定业务。",
            objectives: [
                "能解释任务控制块中任务函数、周期、上次运行时间和使能状态的含义。",
                "能完成“到期判断—执行—更新时间”的调度流程。",
                "能识别周期任务、事件任务和阻塞函数对系统实时性的影响。",
                "能为按键、LED、串口和传感器安排合理的调用周期。"
            ],
            layers: [
                { name: "任务描述结构体", talk: "结构体把一个任务的元数据放在一起。函数指针说明执行什么，period 说明多久执行，last_run 说明上次何时执行，enable 控制任务是否参与调度。", code: ["typedef struct {", "    void (*task)(void);", "    uint32_t period_ms;", "    uint32_t last_run_ms;", "    uint8_t enable;", "} Task_t;"], check: "如果任务函数没有参数，函数指针原型是否必须完全匹配？" },
                { name: "到期判断", talk: "调度器读取统一毫秒计数，用 now - last_run >= period 判断到期。差值法可以处理无符号计数自然溢出。", code: ["if ((uint32_t)(now - task->last_run_ms) >= task->period_ms)", "{", "    task->task();", "    task->last_run_ms = now;", "}"], check: "为什么不推荐把判断写成 now == last_run + period？" },
                { name: "执行边界", talk: "调度器只调用任务，不应该知道 LED 的电平逻辑、按键的消抖算法或协议帧格式。任务内部仍要保持短小，不能用长时间阻塞破坏其他任务。", code: ["Scheduler_Run()", "    → APP_KEY_Task()", "    → APP_LED_Task()", "    → APP_UART_Task()", "    → APP_ADC_Task()"], check: "一个任务运行 30 ms，而周期是 10 ms，会对其他任务造成什么影响？" },
                { name: "初始化与注册", talk: "系统初始化阶段完成硬件初始化和任务表建立，主循环只做调度。新增业务时优先增加 APP 文件和任务条目，不要把大段逻辑塞进 Function.c。", code: ["System_Init();", "Scheduler_Init();", "Scheduler_Add(APP_KEY_Task, 10U);", "while (1) { Scheduler_Run(); }"], check: "新增一个传感器任务时，哪部分属于初始化，哪部分属于每周期运行？" }
            ],
            demo: [
                "先注册两个只翻转不同 GPIO 的任务，周期分别设为 100 ms 和 500 ms。",
                "加入一个按键扫描任务，说明扫描周期与事件识别延迟之间的关系。",
                "故意在一个任务里加入阻塞 delay，观察其他 LED 周期发生的变化。",
                "移除阻塞代码，改用状态机或时间差，比较系统响应。"
            ],
            troubleshooting: [
                { symptom: "某任务只运行一次", cause: "任务未重新更新时间、enable 被清零或周期设置为异常值。", check: "打印任务索引、enable、period 和 last_run。" },
                { symptom: "任务越多越慢", cause: "任务内部存在阻塞循环或一次处理过多工作。", check: "测量每个任务执行时间，把大任务拆成状态机步骤。" },
                { symptom: "启动后任务不运行", cause: "没有注册、注册数组长度错误或初始化顺序不对。", check: "在注册处和 Scheduler_Run 入口各加一次可观察标记。" }
            ],
            questions: [
                "调度器的周期是“保证执行时间”吗？为什么不是？",
                "周期任务和按键事件任务为什么可以同时存在？",
                "作业：用结构体设计一个包含名称、周期、使能和运行次数的任务控制块。"
            ],
            transition: "调度器稳定后，后续每一个外设 APP 都可以作为独立任务接入，而不必互相复制时间逻辑。"
        },
        "low-power": {
            title: "讲授指南：低功耗的核心是“停止什么、靠什么醒来”",
            lead: "低功耗不是简单地在 while(1) 里加 delay，而是系统时钟、外设、唤醒源和恢复流程的整体设计。",
            opening: "先问学生：如果设备 99% 的时间都在等待按键，为什么还要让 CPU 全速执行空循环？再问第二个问题：CPU 睡着之后，谁负责把它叫醒？只有把这两个问题同时回答，低功耗设计才完整。",
            objectives: [
                "区分空闲等待、睡眠、深度睡眠以及复位式唤醒的差别。",
                "理解进入低功耗前为什么要处理外设、GPIO、缓存和唤醒标志。",
                "能设计按键/RTC/外部中断唤醒后的恢复顺序。",
                "能用电流测量而不是“感觉变安静了”判断低功耗是否成功。"
            ],
            layers: [
                { name: "功耗来源", talk: "先建立功耗预算：CPU、系统时钟、GPIO 电平、定时器、串口、ADC、显示屏和外部器件都可能消耗电流。低功耗前要明确哪些资源必须保留。", code: ["功耗 ≈ 活动模块数量 × 活动时间 × 工作电流", "GPIO 悬空可能产生额外电流", "OLED、RS485 收发器和传感器要单独检查"], check: "学生能否列出板上一个可能比 MCU 睡眠电流更大的外部负载？" },
                { name: "进入低功耗", talk: "进入前先保存状态、停止不必要外设、配置唤醒源、清理旧标志，再执行 WFI/WFE 或芯片对应低功耗 API。顺序错误会造成马上唤醒或无法唤醒。", code: ["保存应用状态", "配置唤醒源", "清除旧唤醒标志", "关闭非必要外设", "执行 __WFI() / 芯片低功耗入口"], check: "为什么要在进入前清除旧的唤醒标志？" },
                { name: "唤醒与恢复", talk: "唤醒不等于系统恢复完成。恢复后要重新确认系统时钟、外设时钟、GPIO 状态和通信模块状态，再把唤醒原因交给 APP。", code: ["唤醒中断/复位", "恢复时钟与外设", "读取唤醒原因", "APP_Power_HandleWakeup()", "回到调度器"], check: "如果唤醒后串口乱码，首先检查时钟还是协议？为什么？" },
                { name: "测量闭环", talk: "低功耗实验必须记录进入前电流、睡眠电流、唤醒峰值和恢复时间。不同测量仪器的接线方式会改变结果。", code: ["I_active", "I_sleep", "I_wakeup_peak", "T_wakeup_to_ready", "用同一电源路径比较"], check: "只看万用表瞬时读数，为什么可能得出错误结论？" }
            ],
            demo: [
                "先运行空循环，记录板卡工作电流作为基线。",
                "关闭 LED、OLED、串口和不必要定时器，逐项记录电流变化。",
                "配置一个按键或外部中断作为唤醒源，测量按下后恢复到可运行状态的时间。",
                "增加唤醒原因打印或 LED 码，验证是按键唤醒、RTC 唤醒还是复位。"
            ],
            troubleshooting: [
                { symptom: "进入低功耗后立刻醒来", cause: "唤醒标志未清除、引脚电平已经处于有效状态或中断挂起。", check: "读取并清除标志，确认输入电平和中断边沿。" },
                { symptom: "按键无法唤醒", cause: "唤醒源没有打开、引脚复用错误或按键电平与触发边沿相反。", check: "先用普通 GPIO 读电平，再逐层核对 EXTI/唤醒配置。" },
                { symptom: "醒来后外设不工作", cause: "系统时钟或外设时钟没有恢复，DMA/USART 状态仍停留在睡眠前。", check: "把恢复函数拆成时钟、GPIO、外设、APP 四步检查。" }
            ],
            questions: [
                "低功耗模式越深越好吗？请从唤醒时间和保留资源回答。",
                "为什么低功耗课程必须结合电流表或功率分析仪？",
                "作业：画出“正常运行—准备休眠—休眠—唤醒—恢复—正常运行”的状态图。"
            ],
            transition: "功耗状态机的本质是系统状态管理；下一步可以把同样的状态思路迁移到 Bootloader、RTC 和通信协议。"
        },
        bootloader: {
            title: "讲授指南：升级首先是边界和失败安全",
            lead: "Bootloader 不是“跳转到 APP 的几行代码”，而是一套对启动位置、镜像合法性、传输失败和回滚策略负责的系统。",
            opening: "先问：如果升级过程中突然断电，设备下次上电应该进入哪里？如果收到一个长度正确但内容被破坏的固件，能不能跳转？通过这两个问题，把 Bootloader 从神秘跳转函数还原成可验证的启动决策。",
            objectives: [
                "能区分 Bootloader、APP、升级包、启动标志和向量表的职责。",
                "能说明镜像长度、地址范围、校验值和版本号为什么都需要检查。",
                "能设计升级状态机，并说明断电发生在每一个阶段时的结果。",
                "能理解跳转前关闭中断、恢复栈指针和设置向量表的必要性。"
            ],
            layers: [
                { name: "地址与分区", talk: "先在地图上标出 Bootloader、APP、参数区和升级暂存区。任何地址计算都必须受边界约束，不能只凭一个宏相加。", code: ["BOOT_START", "APP_START", "APP_END", "UPDATE_FLAG_ADDR", "镜像地址必须落在合法 Flash 区间"], check: "APP 起始地址为什么不能随便选一个空闲地址？" },
                { name: "镜像元数据", talk: "升级包至少要能说明自己是谁、多少字节、哪个版本、校验是否正确。元数据本身也要受格式和范围校验。", code: ["magic", "image_length", "version", "crc32", "state: EMPTY / DOWNLOADING / READY / CONFIRMED"], check: "为什么“长度正确”不能证明固件没有损坏？" },
                { name: "传输与写入", talk: "通信层负责分包、序号、确认和重传；Flash 层负责解锁、擦除、按规则写入和读回校验；Bootloader 负责把两者串成状态机。", code: ["接收包 → 校验序号 → 写入 → 读回校验 → ACK", "失败 → NACK / 重传 / 保留旧 APP", "不要边接收边无条件覆盖可运行镜像"], check: "数据包校验失败时，哪一层决定重传？哪一层决定是否跳转？" },
                { name: "安全启动决策", talk: "上电后按优先级判断：是否有有效升级包、是否有待确认镜像、当前 APP 是否有效、是否进入升级模式。跳转前要完成运行环境清理。", code: ["Reset → 检查升级标志", "→ 检查镜像魔数/长度/CRC", "→ 选择 Bootloader 或 APP", "→ 关闭中断并设置 MSP/VTOR 后跳转"], check: "为什么跳转前必须处理 SysTick 和 NVIC 状态？" }
            ],
            demo: [
                "画出一张 Flash 分区图，给每个区域写出起始地址、长度和用途。",
                "用一个模拟升级包演示正常包、长度错误包、CRC 错误包和版本过低包的处理。",
                "在每个升级状态转换处增加可观察日志，模拟接收中断或断电后重新上电。",
                "只在镜像合法且状态为 READY 时允许跳转，最后验证旧 APP 仍可运行。"
            ],
            troubleshooting: [
                { symptom: "升级后无法启动", cause: "向量表、栈指针、APP 起始地址或镜像校验不正确。", check: "先读回 APP 首地址的栈顶和复位向量，再检查地址边界。" },
                { symptom: "断电后进入死循环", cause: "状态标志停在 DOWNLOADING，却没有回退路径。", check: "为每个非终态设计上电处理策略，保留旧 APP 或回到升级模式。" },
                { symptom: "偶尔升级成功、偶尔失败", cause: "分包时序、Flash 擦写时间、缓存或 CRC 范围不一致。", check: "固定包序号、记录每包结果，并定义 CRC 覆盖范围。" }
            ],
            questions: [
                "为什么升级系统一定要有失败安全策略？",
                "Bootloader 和 APP 为什么不能共享一套未经约定的全局状态？",
                "作业：设计一个至少包含 6 个状态的升级状态机，并标注每个状态允许的下一步。"
            ],
            transition: "Bootloader 让我们看到“启动也是状态机”；下一节把时间保存到掉电后仍可恢复的 RTC 系统。"
        },
        rtc: {
            title: "讲授指南：RTC 是时间基准，不只是时分秒变量",
            lead: "RTC 课程要讲清时钟源、计数基准、日历换算、备份域和校准之间的关系。",
            opening: "先问：用 SysTick 计数能不能得到真实日期？它能告诉你开机后过了多久，但断电后计数消失，也不能自动知道年月日。RTC 的价值就是由独立时钟源持续提供长期时间基准。",
            objectives: [
                "能区分系统毫秒计数、RTC 计数器和日历时间。",
                "能解释 LXTAL/IRC 等时钟源选择对精度和功耗的影响。",
                "能完成 RTC 初始化、时间设置、时间读取和唤醒/闹钟的基本链路。",
                "能定位时间走快、走慢、复位丢失和初始化重复覆盖等问题。"
            ],
            layers: [
                { name: "时钟源与备份域", talk: "RTC 依赖独立时钟源和备份域。时钟源决定分频和精度，备份域决定掉电/复位后哪些寄存器仍能保留。", code: ["RTC clock source", "prescaler", "backup domain", "首次上电初始化标志"], check: "为什么每次启动都无条件设置时间会让 RTC 看起来“不走时”？" },
                { name: "时间数据结构", talk: "应用不要只传一个裸整数。结构体可以明确年、月、日、时、分、秒、星期和有效性，减少参数顺序错误。", code: ["typedef struct {", "    uint16_t year;", "    uint8_t month, day;", "    uint8_t hour, minute, second;", "} RTC_Time_t;"], check: "时间结构体为什么需要有效性检查？" },
                { name: "底层初始化", talk: "底层初始化负责打开时钟、选择时钟源、配置预分频、进入写保护流程并等待同步；应用不应该重复触碰这些寄存器。", code: ["RTC_HardwareInit();", "RTC_SetPrescaler(...);", "RTC_WaitSync();", "RTC_SetTime(...);"], check: "如果读取时间总是旧值，先查初始化、同步还是格式化显示？" },
                { name: "应用使用", talk: "APP 层决定何时读取、如何显示、何时产生闹钟事件。读取 RTC 不等于每次都重新初始化 RTC。", code: ["APP_RTC_GetTime(&time);", "APP_RTC_Format(&time, text, size);", "APP_RTC_CheckAlarm(&event);"], check: "显示任务每 1 ms 读取 RTC 是否有必要？为什么？" }
            ],
            demo: [
                "首次上电设置一个可识别的时间，记录备份域初始化标志。",
                "复位后再次读取，验证没有被默认时间覆盖。",
                "让 OLED 或 UART 每秒输出一次时间，比较 SysTick 秒计数和 RTC 秒变化。",
                "人为修改预分频或校准参数，观察时间误差并记录测量方法。"
            ],
            troubleshooting: [
                { symptom: "每次复位时间都回到默认值", cause: "没有保存或判断备份域初始化标志，每次都重新设置。", check: "检查首次初始化条件和备份寄存器读写。" },
                { symptom: "RTC 不走或走得异常快", cause: "时钟源未开启、预分频错误或同步流程不完整。", check: "先确认 RTC 时钟输入，再核对分频公式和同步标志。" },
                { symptom: "日期显示错一天", cause: "闰年、月份天数、时区或 Unix 时间换算边界错误。", check: "用固定边界日期进行单元测试，不要只测当前日期。" }
            ],
            questions: [
                "SysTick 能否替代 RTC？请从掉电和长期精度回答。",
                "为什么 RTC 初始化通常要有“首次初始化”条件？",
                "作业：列出 4 个 RTC 必须测试的边界日期或时间点。"
            ],
            transition: "有了可靠时间，数据存储课程就可以为文件和日志提供时间戳；下一节从 SPI Flash 的字节命令开始。"
        },
        "sd-fatfs": {
            title: "讲授指南：文件系统是在块设备之上的一层规则",
            lead: "SD 卡读写成功，不代表 FATFS 使用正确；要把物理块、磁盘接口、文件系统和应用文件分层讲清。",
            opening: "先问：为什么一张 SD 卡不能直接对“文件名”读写？因为卡本身只理解块地址和数据，文件名、目录、大小、空闲空间都由 FAT 文件系统维护。",
            objectives: [
                "能区分 SD 卡物理介质、底层 diskio、FATFS 和应用文件 API。",
                "能解释挂载、打开、写入、同步、关闭和卸载的生命周期。",
                "能说明 SPI/SDIO 时序、块大小、缓存和并发访问对可靠性的影响。",
                "能设计掉电保护、日志追加和容量不足的处理策略。"
            ],
            layers: [
                { name: "块设备层", talk: "底层驱动只提供按扇区读写和状态查询。它关心 SPI/SDIO、片选、时钟、命令响应和 CRC/超时，不关心文件名。", code: ["disk_initialize()", "disk_status()", "disk_read()", "disk_write()", "disk_ioctl()"], check: "disk_read 能工作但 f_open 失败，故障更可能在哪一层？" },
                { name: "FATFS 层", talk: "FATFS 将扇区组织成引导区、FAT 表、目录项和数据簇。f_mount、f_open、f_write 通过这些规则把块设备变成文件接口。", code: ["FATFS fs;", "f_mount(&fs, '.', 1);", "f_open(&file, 'log.txt', FA_OPEN_APPEND | FA_WRITE);", "f_write(...); f_sync(&file); f_close(&file);"], check: "为什么写入后仍建议 f_sync 或 f_close？" },
                { name: "应用日志层", talk: "APP 层决定记录什么、多久写一次、如何加时间戳和如何应对容量不足。不要把业务格式和 SPI 时序写在一起。", code: ["timestamp, event, value", "APP_Log_Append(...);", "写入失败 → 记录错误状态 → 降低频率或循环覆盖", "不要在中断中写文件"], check: "为什么不能在按键中断里直接 f_write？" },
                { name: "可靠性层", talk: "文件系统写入可能跨多个扇区和 FAT 更新，断电时可能留下不完整记录。可靠设计需要临时文件、校验、同步、恢复扫描或循环日志。", code: ["写临时文件 → f_sync → 重命名", "记录长度 + CRC", "启动时检查未完成记录", "容量不足提前告警"], check: "如果系统随时可能断电，单纯 f_write 后马上返回够不够？" }
            ],
            demo: [
                "先验证 SD 卡底层初始化和单扇区读写，再接入 FATFS。",
                "挂载文件系统，创建一个短文件，写入固定字符串，关闭后重新打开读取并比对。",
                "加入 RTC 时间戳，连续追加日志，观察文件大小和写入耗时。",
                "模拟写入失败、容量不足或突然复位，检查下次启动能否识别异常记录。"
            ],
            troubleshooting: [
                { symptom: "卡能识别但文件打不开", cause: "diskio 返回码、挂载路径、文件系统格式或 SPI 时序有问题。", check: "先记录每个 FATFS 返回码，再分别验证底层块读和挂载。" },
                { symptom: "文件偶尔损坏", cause: "未同步/关闭、断电保护不足、缓存冲突或多任务并发访问。", check: "增加 f_sync、单线程写入和记录 CRC，缩小故障窗口。" },
                { symptom: "写入很慢导致任务超时", cause: "擦除/分配簇耗时，或在高频任务中同步写入。", check: "把日志放进队列，由低频 APP 任务批量写入。" }
            ],
            questions: [
                "FATFS 和 SD 卡驱动是不是同一层？",
                "为什么文件写入要有错误处理而不能忽略返回值？",
                "作业：设计一个掉电安全日志记录格式，至少包含长度、序号、时间戳和校验。"
            ],
            transition: "文件系统建立在存储块之上；下一节先回到更直接的 SPI Flash，理解命令、页写入和擦除边界。"
        },
        "spi-flash": {
            title: "讲授指南：SPI Flash 的难点在时序和状态机",
            lead: "SPI Flash 看似只有读写几个函数，真正需要掌握的是命令序列、忙状态、页边界和擦除粒度。",
            opening: "先让学生看一条写入需求：把 300 字节写到任意地址。硬件并不能一次完成这个动作，因为页写入有边界、写前必须擦除、写命令后芯片还要忙一段时间。",
            objectives: [
                "能读懂 SPI 的 CPOL/CPHA、片选、命令、地址和数据阶段。",
                "能区分页写入、扇区擦除、块擦除和整片擦除的粒度与代价。",
                "能解释 WREN、BUSY/WIP 和写入完成等待的关系。",
                "能设计跨页写入、读回校验和掉电保护的封装。"
            ],
            layers: [
                { name: "SPI 总线层", talk: "SPI 一次传输由 CS 拉低开始，按约定时钟相位发送命令字节、地址字节和数据字节，CS 拉高结束一个事务。", code: ["CS=0", "send opcode", "send address[23:0]", "send/receive data", "CS=1"], check: "如果 CPHA 错误，为什么读 ID 可能全是 0xFF 或 0x00？" },
                { name: "Flash 命令层", talk: "命令不是任意顺序都能执行。写使能、擦除/写入、读取状态寄存器通常构成一条固定流程。", code: ["Write Enable", "Page Program / Sector Erase", "Read Status Register", "while (WIP) wait", "Read Data"], check: "为什么每次擦除或页写之前都要重新写使能？" },
                { name: "地址与页边界", talk: "页写入不能跨越芯片页边界；应用层需要先计算本页剩余空间，再拆分为多个事务。", code: ["page_offset = address % PAGE_SIZE", "chunk = min(length, PAGE_SIZE - page_offset)", "PageProgram(address, chunk)", "address += chunk; length -= chunk;"], check: "不拆分页边界时，芯片可能怎样处理多出的数据？" },
                { name: "可靠性封装", talk: "APP 层不应该直接拼命令。底层提供读写擦除接口，APP 再决定参数区、配置版本、校验和恢复策略。", code: ["Flash_Write(address, data, length)", "Flash_Read(address, data, length)", "Flash_EraseSector(address)", "APP_Config_Save() / APP_Config_Load()"], check: "为什么读回校验比只检查 SPI 函数返回值更可靠？" }
            ],
            demo: [
                "读取 Flash JEDEC ID，确认 SPI 模式、片选和线路连接。",
                "执行写使能、页写入、等待 BUSY 清零、读回比对的最小闭环。",
                "从页末地址开始写一段跨页数据，验证封装是否正确拆分。",
                "写入一份带版本和 CRC 的配置，模拟内容损坏后拒绝加载。"
            ],
            troubleshooting: [
                { symptom: "读 ID 全是 0xFF", cause: "CS、MISO、供电、SPI 模式或命令时序错误。", check: "先用逻辑分析仪确认 CS 和命令，再逐根检查线路。" },
                { symptom: "写入后读回仍是旧值", cause: "未写使能、仍处于 BUSY、地址错误或没有擦除。", check: "读取状态寄存器，确认 WEL/WIP，并核对地址范围。" },
                { symptom: "短数据正常，长数据损坏", cause: "跨页写入没有拆分或缓冲区边界错误。", check: "专门测试页首、页末和跨页三种地址。" }
            ],
            questions: [
                "为什么 Flash 擦除通常比写入更慢？",
                "为什么不能把 Flash 当成 RAM 直接改一个字节？",
                "作业：写出跨页写入函数的伪代码，并标出每次需要等待 BUSY 的位置。"
            ],
            transition: "掌握直接存储后，再学习 SD/FATFS，就能理解文件系统为什么需要更多状态和可靠性策略。"
        },
        "gd32-bottom": {
            title: "讲授指南：读懂 GD32 库函数背后的寄存器模型",
            lead: "本节把“看起来像 API 的初始化代码”拆成宏、枚举、结构体、指针和寄存器写入，帮助学生建立底层阅读能力。",
            opening: "先展示一行 GPIO 初始化代码，问学生：结构体里的 mode、otype、ospeed、pupd 最终写到哪里？如果学生只知道“复制模板”，就从 GPIO_CTL、OCTL、PUD 等寄存器字段逐项还原。",
            objectives: [
                "理解宏、枚举、typedef、结构体、指针和位操作在芯片库中的作用。",
                "能从一个初始化结构体追踪到对应寄存器字段。",
                "能区分“配置描述”与“真正写寄存器”的两个阶段。",
                "能读懂 GD32 外设初始化函数，而不是只记住调用顺序。"
            ],
            layers: [
                { name: "宏与地址", talk: "宏把端口、外设、位号和复用值写成可读名称，同时保留编译期常量特性。外设实例本质上是映射到固定地址的寄存器结构体指针。", code: ["#define GPIO_PIN_0  ((uint32_t)0x00000001)", "GPIOA / GPIOB / GPIOC", "USART0 / ADC0 / TIMER3", "外设基地址 → 寄存器结构体"], check: "宏和变量的主要区别是什么？为什么寄存器地址常用宏？" },
                { name: "枚举与可读配置", talk: "枚举把一组有限选项命名，例如输入输出模式、上拉下拉、复用功能和 DMA 方向。它提升可读性，但最终仍会转换成位字段值。", code: ["gpio_mode = GPIO_MODE_OUTPUT", "gpio_pupd = GPIO_PUPD_PULLUP", "usart_parity = USART_PM_NONE", "dma_direction = DMA_MEMORY_TO_PERIPH"], check: "枚举项能否随意混用？如何从定义确认它对应哪个数值？" },
                { name: "初始化结构体", talk: "结构体是一次性描述外设配置的容器。填结构体只是准备参数，调用 init 函数后，库函数才把每个字段拆成寄存器操作。", code: ["gpio_parameter_struct gpio_init_struct;", "gpio_init_struct.mode = ...;", "gpio_init_struct.pupd = ...;", "gpio_init(GPIOE, &gpio_init_struct);"], check: "结构体变量未初始化可能带来什么风险？为什么常见模板会先 memset 或使用默认初始化函数？" },
                { name: "寄存器与位操作", talk: "底层最终通过读改写、掩码、移位和写入完成配置。理解位操作后，学生可以判断库函数是否修改了预期字段。", code: ["reg &= ~mask;", "reg |= (value << shift) & mask;", "REG = reg;", "SET/RESET/TOGGLE 通常对应不同硬件寄存器"], check: "为什么修改一个字段时不能直接覆盖整个寄存器？" }
            ],
            demo: [
                "选 GPIO 初始化结构体，把每个成员对应到 GPIO 控制寄存器的字段。",
                "选 USART 初始化结构体，把波特率、字长、停止位、校验和使能逐项解释。",
                "在调试器中观察初始化前后的寄存器值，核对结构体字段是否生效。",
                "将一个库函数调用改写成“概念上的寄存器操作”，再恢复库函数写法。"
            ],
            troubleshooting: [
                { symptom: "结构体编译通过但硬件配置错误", cause: "成员遗漏、枚举选错、端口实例传错或初始化顺序错误。", check: "逐项打印/观察结构体和最终寄存器，不要只看函数是否返回。" },
                { symptom: "GPIO 输出模式正常但没有电平", cause: "输出数据寄存器、端口时钟或引脚复用仍未正确设置。", check: "按时钟、模式、复用、输出数据四步检查。" },
                { symptom: "改一个位导致其他外设行为变化", cause: "直接覆盖整个寄存器，破坏了其他位。", check: "使用掩码读改写，并确认寄存器是否支持独立置位/清零。" }
            ],
            questions: [
                "结构体本身会不会自动配置硬件？",
                "为什么芯片库喜欢使用枚举而不是直接让用户填数字？",
                "作业：选择一个 GPIO 初始化结构体，画出每个成员到寄存器位域的映射。"
            ],
            transition: "理解结构体和寄存器之后，下一节把这些知识用于最直观的 GPIO 与 LED 模块。"
        },
        "gpio-led": {
            title: "讲授指南：LED 是验证分层最好的第一个外设",
            lead: "LED 代码少，但包含时钟、GPIO 模式、输出电平、有效电平和 APP 任务五个必须讲清的知识点。",
            opening: "先不要直接写闪烁。先确认原理图的 LED 引脚、LED 是高电平还是低电平有效，再决定底层接口。学生要知道“LED 亮”是物理现象，“LED_On”是经过逻辑封装的应用接口。",
            objectives: [
                "能根据原理图确定 LED 端口、引脚和有效电平。",
                "能使用 GPIO 初始化结构体配置输出模式、速度和上下拉。",
                "能把 LED 原始输出封装为 On、Off、Toggle 等稳定接口。",
                "能在 APP_LED 中实现周期任务，而不是把闪烁逻辑放到底层。"
            ],
            layers: [
                { name: "原理图与有效电平", talk: "先看 LED 串联电阻和接地/接电源方向。如果 MCU 输出低电平时电流流过 LED，那么逻辑上的 On 对应 GPIO_RESET。", code: ["LED 引脚：PD10～PD15", "ucLed[6]：逻辑状态映射", "LED_ON_LEVEL / LED_OFF_LEVEL", "先定义电气有效，再定义软件语义"], check: "为什么“写 1”不一定代表 LED 亮？" },
                { name: "GPIO 初始化", talk: "底层先打开 GPIOD 时钟，再将 PD10～PD15 配为推挽输出，并设置合适速度。初始化末尾写入安全默认电平，避免上电瞬间误亮。", code: ["rcu_periph_clock_enable(RCU_GPIOD);", "gpio_mode_set(GPIOD, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_10 | ...);", "gpio_output_options_set(GPIOD, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, ...);"], check: "为什么初始化时要先设置一个已知安全电平？" },
                { name: "硬件接口", talk: "LED.c 只提供原始且稳定的 LED_Set、LED_On、LED_Off、LED_Toggle 等接口，不保存“闪烁多久”这类业务状态。", code: ["void LED_Init(void);", "void LED_Set(uint8_t index, uint8_t on);", "void LED_Toggle(uint8_t index);", "uint8_t LED_Get(uint8_t index);"], check: "LED_Toggle 放在底层是否合理？闪烁周期应该放在哪里？" },
                { name: "APP 任务", talk: "APP_LED.c 根据调度周期和业务状态决定什么时候调用底层接口。这样同一套底层可以支持常亮、闪烁、故障码和流水灯。", code: ["void APP_LED_Task(void)", "{", "    if (APP_LED_IsBlinkDue()) { LED_Toggle(0U); }", "}"], check: "如果把 delay 写进 LED_Toggle，会影响哪些上层任务？" }
            ],
            demo: [
                "断电确认原理图中的 LED 引脚和有效电平，再上电观察默认状态。",
                "单独调用 LED_On/LED_Off 验证每一路，不要一开始就运行流水灯。",
                "加入 APP_LED 周期任务，让一个 LED 以 500 ms 周期翻转。",
                "再加入按键事件控制常亮/熄灭，验证 KEY 和 LED 的应用层组合。"
            ],
            troubleshooting: [
                { symptom: "所有 LED 都不亮", cause: "端口时钟未开、引脚错、初始化未调用或有效电平判断反了。", check: "先直接测 GPIO 电平，再检查 LED 电路方向。" },
                { symptom: "某一路 LED 不受控", cause: "位掩码、数组索引或 PD10～PD15 映射偏移错误。", check: "逐路验证 index 到 pin 的映射表。" },
                { symptom: "LED 闪烁时按键变得迟钝", cause: "APP_LED 使用阻塞延时或任务周期过长。", check: "改用 SysTick 时间差，测量任务执行时间。" }
            ],
            questions: [
                "LED 的有效电平应该写在 APP 里还是硬件层？为什么？",
                "为什么 LED 底层不应该实现“闪烁 10 次后停止”？",
                "作业：为 6 路 LED 设计一个逻辑索引到 GPIO 引脚的映射结构体。"
            ],
            transition: "LED 作为输出端已经分层完成，下一节学习输入端 KEY，并把原始电平变成消抖后的事件。"
        },
        key: {
            title: "讲授指南：按键课程要从电平走到事件",
            lead: "按键不是读一次 GPIO 就结束；本课要建立“原始电平—消抖—按下/释放—单击/双击/长按—组合键”的事件链。",
            opening: "先让学生按住一个按键，观察为什么一次按下可能读出多个跳变。再问：业务真正关心的是 PE7 变低了，还是“Key1 单击”？前者属于底层，后者属于 APP 事件层。",
            objectives: [
                "能按原理图使用 PE7、PE8、PE9、PE10、PE11 作为低电平有效输入。",
                "能写出只负责 GPIO 初始化和原始读取的 KEY 硬件层。",
                "能用结构体保存按键状态、事件、计数和组合键信息。",
                "能在需要时选择软件消抖；启用高级事件时再使用统一时基完成长按和双击识别。"
            ],
            layers: [
                { name: "硬件输入", talk: "按键硬件层打开 GPIOE 时钟，把 PE7～PE11 配为输入并使用内部上拉，按下时读取到低电平。PA0 的唤醒按键要与普通 PE 按键的职责区分。", code: ["KEY1 → PE7", "KEY2 → PE8", "KEY3 → PE9", "KEY4 → PE10", "KEY5 → PE11", "KEY_ACTIVE_LEVEL = RESET"], check: "如果上拉输入没有按键，读到的默认电平应该是什么？" },
                { name: "原始读取", talk: "KEY.c 只提供 key_read_raw()、key_is_pressed() 等原始接口，不在这里判断双击、长按，也不直接控制 LED。", code: ["uint8_t key_read_raw(void);", "uint8_t key_is_pressed(uint8_t key_id);", "返回位图：bit0~bit4 对应 PE7~PE11"], check: "为什么原始读取可以返回位图，而不直接返回“单击事件”？" },
                { name: "结构体状态机", talk: "APP_KEY 为每个按键保存稳定状态、上一次采样、按下时间、点击次数和待发事件；组合键则保存按键掩码和组合状态。", code: ["typedef struct {", "    uint8_t stable_state;", "    uint8_t last_sample;", "    uint32_t press_tick;", "    uint8_t click_count;", "    uint16_t pending_events;", "} APP_KeyState_t;"], check: "为什么事件必须先保存起来，再由应用读取？" },
                { name: "事件输出", talk: "消抖后才能产生按下/释放；单击、双击、长按和组合键是更高层语义。LED、蜂鸣器或协议发送只消费事件，不需要知道 GPIO 引脚。", code: ["APP_Key_Scan();", "event = APP_Key_GetEvent();", "APP_Key_GetComboEvent(&mask);", "APP_LED_HandleKeyEvent(event);"], check: "如果多个应用都要使用按键事件，为什么不能让它们各自再读一次 GPIO？" }
            ],
            demo: [
                "先只调用 key_read_raw，打开串口打印 PE7～PE11 位图，确认按下为 0、释放为 1。",
                "再打开软件消抖，单次按下只允许生成一次按下事件。",
                "启用双击、长按和组合键状态机，逐项演示按下时间、释放间隔和组合掩码。",
                "让 APP_LED 消费事件，验证 KEY.c 不需要知道 LED 的任何业务。"
            ],
            troubleshooting: [
                { symptom: "按一次产生多个事件", cause: "没有消抖，或把不稳定原始采样直接交给业务。", check: "先打印原始位图，再打印稳定状态和事件，区分问题层次。" },
                { symptom: "按键逻辑反了", cause: "低电平有效却按高电平判断，或上拉/下拉配置与电路不一致。", check: "用万用表确认释放和按下电平，再核对 KEY_ACTIVE_LEVEL。" },
                { symptom: "双击经常变成单击", cause: "双击等待窗口太短，或释放/第二次按下的状态转换不完整。", check: "记录每次状态、tick 和 click_count，先验证状态机再调参数。" },
                { symptom: "组合键偶尔漏掉一个键", cause: "不同按键采样不同步、组合窗口过短或读取位图时状态不稳定。", check: "使用同一帧位图作为组合判断输入，并统一采样时刻。" }
            ],
            questions: [
                "为什么消抖可以只做稳定状态，而单击/双击需要额外状态？",
                "为什么组合键应该基于同一帧按键位图判断？",
                "作业：画出一个按键从释放到按下、长按、释放的状态转换图，并标出事件产生点。"
            ],
            transition: "按键事件可以触发 LED、串口和协议动作；下一节先把数据可靠地送到串口，再进入 RS485 协议。"
        },
        uart: {
            title: "讲授指南：UART 要从引脚波形讲到 DMA 发送",
            lead: "串口不是“调用 printf”这么简单，要把 GPIO 复用、USART 参数、轮询发送、DMA 搬运和 APP 封装串成一条链。",
            opening: "先问：发送一个字符时，CPU 是不是一直盯着 TXE？当数据量增大时，轮询会占用多少时间？由此引出 UART 底层初始化、字节发送、字符串发送和 DMA 发送的层次差异。",
            objectives: [
                "能根据工程原理图确认 USART0 的 PA9 TX、PA10 RX 和复用功能。",
                "能解释波特率、数据位、停止位、校验和模式等初始化结构体成员。",
                "能区分发送数据寄存器空、发送完成和 DMA 传输完成。",
                "能在 APP 层封装非阻塞发送、忙状态和发送完成查询。"
            ],
            layers: [
                { name: "GPIO 与 USART0", talk: "PA9/PA10 先由普通 GPIO 切换为 USART0 复用功能，再打开 USART0 时钟并配置 8N1、无硬件流控。顺序错了，寄存器配置正确也没有波形。", code: ["PA9 → USART0_TX", "PA10 → USART0_RX", "GPIO_AF_7", "8 data bits, no parity, 1 stop bit"], check: "为什么先配置 GPIO 复用，再打开 USART 外设并使能？" },
                { name: "轮询发送", talk: "轮询发送通常等待发送数据寄存器空，再写入一个字节；发送完成标志表示最后一位已经发出，不能与 TXE 混为一谈。", code: ["while (!usart_flag_get(USART0, USART_FLAG_TBE)) {}", "usart_data_transmit(USART0, byte);", "最后一个字节发出后再检查 TC"], check: "RS485 切换 DE 时应该参考 TXE 还是 TC？" },
                { name: "DMA 发送", talk: "DMA 从内存按长度搬运数据到 USART0 数据寄存器，CPU 只负责准备缓冲区和启动传输。DMA1 CH7、DMA_SUBPERI4 等资源必须登记，不能与 ADC 采样冲突。", code: ["DMA1 CH7 → USART0_TX", "direction: memory to peripheral", "memory increment: enable", "peripheral increment: disable", "data width: 8 bit"], check: "为什么 DMA 发送缓冲区在传输完成前不能被修改？" },
                { name: "APP 发送封装", talk: "APP_UART.c 可以提供 APP_UART_Send、APP_UART_IsBusy、APP_UART_WaitComplete 等接口；协议层只提交数据，不直接操作 DMA 寄存器。", code: ["APP_UART_Send(buffer, length);", "if (!APP_UART_IsBusy()) { ... }", "发送完成 → 释放缓冲区/继续状态机"], check: "发送函数为什么需要明确“数据何时可以复用”？" }
            ],
            demo: [
                "用串口工具先验证轮询发送单字节和固定字符串，确认 8N1 参数。",
                "用逻辑分析仪观察起始位、数据位、停止位和字节间隔。",
                "切换到 DMA 发送同一字符串，观察 CPU 是否仍需要逐字节等待。",
                "故意在 DMA 忙时重复发送，验证 APP 层返回忙状态，而不是覆盖当前缓冲区。"
            ],
            troubleshooting: [
                { symptom: "串口完全没有波形", cause: "GPIO 复用、USART 时钟、发送使能或 TX 引脚错误。", check: "先测 PA9，再查外设寄存器和复用配置。" },
                { symptom: "乱码但有波形", cause: "波特率、时钟、校验、停止位或串口工具参数不一致。", check: "两端逐项对齐 8N1 和实际时钟。" },
                { symptom: "DMA 只发前几个字节", cause: "长度错误、内存地址错误、DMA 通道/子外设选择错误或缓冲区被覆盖。", check: "核对发送长度、DMA 状态、缓冲区生命周期和资源表。" },
                { symptom: "发送完成后立刻复用缓冲区导致尾部错误", cause: "只等待 DMA 计数归零，没有等待 USART 最后一位真正发出。", check: "区分 DMA 完成与 USART TC，再决定缓冲区何时可复用。" }
            ],
            questions: [
                "TXE、TC、DMA 完成分别代表什么？",
                "为什么 DMA 不等于自动解决了缓冲区生命周期？",
                "作业：设计一个串口发送接口，写出 busy、完成、超时三种返回结果。"
            ],
            transition: "USART0 解决了点对点串口链路；下一节把 USART1、DE 电平和 DMA 组织成 RS485 发送接口。"
        },
        protocol: {
            title: "讲授指南：协议层是在字节流上建立边界和意义",
            lead: "RS485 只规定电气传输方向和差分接口，不会自动产生 Modbus 帧；协议必须自己定义边界、字段、校验和状态。",
            opening: "先问：串口收到的 0x01、0x03、0x00、0x10 分别是什么意思？如果没有帧格式，接收方无法知道长度、地址和校验范围。协议课要从“字节”上升到“可验证的数据包”。",
            objectives: [
                "能区分 UART、RS485 和 Modbus 的职责边界。",
                "能按字段说明地址、功能码、数据、长度和 CRC 的作用。",
                "能设计发送请求、等待应答、超时、重试和错误处理状态机。",
                "能检查 ASCII/十六进制表示、大小端和 CRC 覆盖范围错误。"
            ],
            layers: [
                { name: "物理与链路层", talk: "USART1 通过 PA2/PA3 连接收发器，PA1 DE 控制发送方向。硬件层负责初始化和发送切换，协议层不直接写 PA1。", code: ["USART1_TX → RS485 收发器 DI", "USART1_RX ← RS485 收发器 RO", "PA1 → DE/RE 方向控制", "发送前 DE=1，最后一位发出后 DE=0"], check: "为什么 DE 不能在 DMA 计数归零的瞬间就关闭？" },
                { name: "帧结构", talk: "协议帧要把固定字段和可变字段定义清楚。长度字段、功能码和 CRC 的顺序必须在收发双方完全一致。", code: ["[地址][功能码][长度/寄存器][数据][CRC_L][CRC_H]", "帧长度由协议规则决定", "CRC 覆盖范围必须固定"], check: "接收方如何知道一帧何时结束？至少列出两种方法。" },
                { name: "发送状态机", talk: "APP_RS485 不应该一次函数调用里无限等待。它应使用结构体记录请求、发送状态、超时 tick、重试次数和应答缓冲区。", code: ["IDLE → BUILD_FRAME → DMA_SENDING", "→ WAIT_RESPONSE → CHECK_CRC", "→ DONE / RETRY / ERROR"], check: "为什么超时必须由统一时基驱动，而不是死循环等待？" },
                { name: "数据解释", talk: "协议层把字节数组转换成寄存器值、浮点值或业务对象，并处理大小端、符号位、缩放系数和异常码。", code: ["raw_u16 = (buf[0] << 8) | buf[1]", "value = raw_u16 * scale + offset", "CRC 错误 / 功能码错误 / 地址错误分别处理"], check: "为什么“收到 2 个字节”还不能说明数值正确？" }
            ],
            demo: [
                "先手工构造一帧固定请求，打印十六进制字节和 CRC。",
                "观察发送前 DE、发送中 TX、最后一位后的 DE 时序。",
                "用正常应答、CRC 错误、功能码错误和超时四种输入驱动状态机。",
                "把协议层解析出的值交给 LED/OLED 或日志模块，验证各层接口边界。"
            ],
            troubleshooting: [
                { symptom: "对端完全无响应", cause: "DE 方向、A/B 线、波特率、帧格式或设备地址错误。", check: "先确认电气方向，再抓完整帧，不要先怀疑 CRC。" },
                { symptom: "对端收到但回复异常", cause: "功能码、长度、大小端或 CRC 覆盖范围不一致。", check: "把原始十六进制帧与协议表逐字节对照。" },
                { symptom: "偶发粘包或拆包", cause: "接收边界策略不明确，或把一次 read 当成一次完整帧。", check: "使用长度、结束符、空闲间隔或状态机确定帧边界。" },
                { symptom: "总线释放过早", cause: "DE 根据 DMA 完成而不是 USART TC 关闭。", check: "同时记录 DMA 完成时刻和 TX 完成时刻。" }
            ],
            questions: [
                "RS485 和 Modbus 是同一个东西吗？",
                "协议状态机为什么比一个“发送后立刻接收”的函数更可靠？",
                "作业：定义一个包含地址、命令、长度、数据和 CRC 的自定义帧，并写出异常路径。"
            ],
            transition: "协议能可靠搬运数据后，下一节学习 ADC/DAC，让设备既能读取模拟量，也能输出并回读模拟电压。"
        },
        adda: {
            title: "讲授指南：ADC/DAC 要把电压、编码和 DMA 对齐",
            lead: "本课同时讲输入与输出，但必须先明确板载资源：ADC 板载接口是 PC0，DAC 输出为 PA4；DAC 回读需外接 PA4 到 PC1。",
            opening: "先问：电位器的 1.65 V 为什么在程序里会变成一个 12 位整数？再问：DAC 输出的电压如何被 ADC 再次读回来？由电压—量化编码—DMA—APP 浮点换算建立完整闭环。",
            objectives: [
                "能根据原理图确认 PC0 是板载 ADC 输入，PA4 是 DAC 输出，PC1 仅用于 PA4 外接回读。",
                "能解释 ADC 分辨率、参考电压、采样时间和触发源。",
                "能说明 TIMER3 CH3、DMA1 CH0/CH2 与 ADC 采样的关系，并避开 USART DMA 资源。",
                "能使用 APP_ADC_GetPC0Voltage 和 APP_DAC_GetReadbackVoltage 获取 V 单位浮点结果。"
            ],
            layers: [
                { name: "模拟引脚与资源", talk: "先看原理图和资源表。板载 VR1 接 PC0/ADC0 通道10；PA4 是 DAC0_OUT0；只有把 PA4 外接到 PC1，ADC1 通道11 才能完成 DAC 回读。", code: ["PC0 → ADC0 channel 10 → 板载电位器", "PA4 → DAC0_OUT0 → 输出电压", "PA4 外接 PC1 → ADC1 channel 11 → DAC 回读", "PC1 不是第二个板载模拟输入"], check: "为什么不能直接说“PC1 就是板上第二个 ADC 接口”？" },
                { name: "ADC 初始化结构体", talk: "底层需要配置模拟模式、ADC 时钟、分辨率、扫描/连续模式、外部触发、采样时间和 DMA 请求。结构体每个成员都对应一个采样行为。", code: ["adc_parameter_struct", "resolution = ADC_RESOLUTION_12B", "data_alignment = ADC_DATAALIGN_RIGHT", "external_trigger = TIMER3_CH3", "channel = ADC_CHANNEL_10 / ADC_CHANNEL_11"], check: "采样时间过短会怎样？为什么高阻源更需要关注采样时间？" },
                { name: "DMA 采样链路", talk: "TIMER3 CH3 触发 ADC 转换，ADC 转换完成发出 DMA 请求，DMA 将 12 位结果搬入内存。DMA1 CH0 用于板载 PC0，DMA1 CH2 用于 PC1 回读，不能与 USART0 DMA1 CH7 冲突。", code: ["TIMER3 CH3 → ADC trigger", "ADC0 → DMA1 CH0 → adc_pc0_buffer", "ADC1 → DMA1 CH2 → dac_readback_buffer", "采样频率由触发源决定"], check: "为什么不用主循环频繁读 ADC 来代替定时触发 DMA？" },
                { name: "DAC 与 V 单位 APP", talk: "DAC 底层输出 12 位编码；APP 层将 ADC 编码按 code * Vref / 4095 转换为伏特浮点数。回读接口必须先确认 PA4 到 PC1 的物理跳线。", code: ["DAC_SetValue(2048U);", "voltage = (float)code * 3.3f / 4095.0f;", "APP_ADC_GetPC0Voltage();", "APP_DAC_GetReadbackVoltage();"], check: "为什么 12 位 ADC 的最大编码是 4095？参考电压变化会影响什么？" }
            ],
            demo: [
                "改变板载 VR1，读取 PC0 原始编码和 V 单位浮点值，检查电压变化方向。",
                "输出 DAC 编码 0、2048、4095，先用万用表测量 PA4。",
                "将 PA4 外接到 PC1，再读取 DAC 回读原始编码和电压。",
                "检查 DMA 资源表，确认 ADC、USART0、USART1 的通道没有冲突，并说明每条链路的触发关系。"
            ],
            troubleshooting: [
                { symptom: "ADC 一直为 0 或满量程", cause: "模拟引脚模式、通道号、接线、参考电压或触发/DMA 没有正确工作。", check: "先断开 DMA，验证单次转换和引脚电压，再恢复连续采样。" },
                { symptom: "电压读数跳动", cause: "输入源阻抗、采样时间、参考电压、地线或没有做合理平均。", check: "用固定电压源对比，并记录原始编码而不只看浮点结果。" },
                { symptom: "DAC 有输出但回读为 0", cause: "PA4 没有接到 PC1、ADC1 未初始化或 DMA1 CH2 没有搬运。", check: "先用万用表确认 PA4，再分开验证 PC1 电平和 ADC1。" },
                { symptom: "加入 ADC 后 USART DMA 异常", cause: "DMA 通道、子外设选择或内存地址配置冲突。", check: "对照资源表逐条登记 DMA 通道，禁止复用同一通道。" }
            ],
            questions: [
                "ADC 编码和电压值为什么不能混用同一个变量名？",
                "DAC 回读为什么需要外部连线，软件不能凭空读取 PA4？",
                "作业：给出一个 12 位 ADC 编码到 V 的换算公式，并说明校准时要测哪些参数。"
            ],
            transition: "模拟数据已经可以被采集和换算，下一节用 OLED 把这些状态以可视化方式呈现出来。"
        },
        oled: {
            title: "讲授指南：OLED 是总线、命令和像素的组合",
            lead: "I²C OLED 课程不能只停留在“调用显示函数”，要讲清地址、起始/停止、控制字节、命令/数据和显存映射。",
            opening: "先问：向 OLED 写入字符，字符为什么不会自动出现在屏幕？因为屏幕控制器需要先收到命令设置地址模式，再收到字模数据写入显存。I²C 只是把这些字节送过去。",
            objectives: [
                "能识别 I²C 的 SDA、SCL、上拉、电平和设备地址。",
                "能区分 OLED 初始化命令、显存地址设置和显示数据。",
                "能把底层总线传输、OLED 驱动和 APP 页面绘制分层。",
                "能用逻辑分析仪或状态码定位无 ACK、花屏和刷新过慢问题。"
            ],
            layers: [
                { name: "开漏与释放", talk: "开漏输出只有主动拉低和释放两种动作；释放不是主动输出高，而是关闭下拉管，由外部上拉电阻把总线恢复为高。MCU 与 OLED 形成线与关系：任意一方拉低，SDA 就是低；双方释放，SDA 才是高。发送完 8 位后，主机必须释放 SDA，才能把 ACK 的控制权交给 OLED。", code: ["gpio_output_options_set(..., GPIO_OTYPE_OD, ...)", "输出 0 → NMOS 导通 → 总线低", "输出 1/高阻 → 释放下拉 → 上拉恢复高", "ACK 前：gpio_mode_set(SDA, GPIO_MODE_INPUT, ...)", "主机释放 SDA → OLED 拉低 ACK"], check: "为什么 ACK 阶段主机不能继续把 SDA 推挽输出为高电平？" },
                { name: "I²C 物理层", talk: "SDA、SCL 都是开漏/开集电极方式，需要上拉；总线空闲为高电平，起始和停止由 SDA 在 SCL 高电平期间变化定义。读时序图时，要先看 SCL 的采样窗口，再看 SDA 是否在低电平期间准备、在高电平期间保持。", code: ["SCL/SDA idle = HIGH", "START: SDA high → low while SCL high", "D7...D0：SDA 在 SCL 低期间改变", "ACK：第 9 个时钟由从机拉低", "STOP: SDA low → high while SCL high"], check: "数据位为什么要求 SDA 在 SCL 高电平期间保持稳定？" },
                { name: "地址与控制字节", talk: "设备地址、读写位和控制字节共同决定 OLED 如何解释后续数据。地址错一位，整屏可能没有任何响应。", code: ["START → slave address + W → ACK", "control byte: command/data", "payload bytes → ACK", "STOP"], check: "命令和数据为什么必须通过控制字节区分？" },
                { name: "驱动层", talk: "当前 OLED 硬件层负责初始化序列、设置页地址/列地址、写命令、写数据和刷新显存。它不应该决定业务页面显示什么。", code: ["OLED_Init();", "OLED_WR_Byte(command, OLED_CMD);", "OLED_WR_Byte(data, OLED_DATA);", "OLED_Refresh();"], check: "如果只写显存不发地址设置，数据可能落到哪里？" },
                { name: "APP 显示层", talk: "当前 APP_OLED 负责把“第几行显示什么”转换成稳定接口，并由应用决定什么时候刷新；本次不擅自加入 OLED 调度任务。", code: ["APP_OLED_Init();", "APP_OLED_ShowLine16(0U, \"GD32 CIMC\");", "APP_OLED_ShowLine16(1U, \"OLED READY\");", "APP_OLED_Refresh();"], check: "为什么显示刷新需要节流？" }
            ],
            demo: [
                "先只扫描 I²C 地址，确认 OLED 有 ACK，再运行初始化命令。",
                "用开漏示意图解释“拉低”和“释放”的区别，再逐段读完整时序图：空闲、START、D7～D0、ACK、STOP。",
                "抓取 ACK 波形，确认第 8 位结束后 SDA 由主机释放、由 OLED 在第 9 个时钟拉低。",
                "显示固定测试图案、全屏点亮和清屏，确认显存地址没有错位。",
                "显示 PC0 电压、KEY 事件和 USART 状态，验证 OLED 只是消费 APP 数据。",
                "降低刷新频率，观察总线占用和主循环响应的变化。"
            ],
            troubleshooting: [
                { symptom: "总线无 ACK", cause: "供电、上拉、地址、SDA/SCL 交换或电平不匹配。", check: "先测空闲电平，再扫描地址，最后抓完整起始波形。" },
                { symptom: "ACK 一直为高", cause: "主机没有释放 SDA，或 SDA 被配置成推挽输出并持续推高。", check: "观察第 8 位结束到第 9 个时钟之间的引脚模式和 SDA 波形。" },
                { symptom: "释放后 SDA 仍为低", cause: "上拉电阻缺失、阻值不合适，或总线上的某个设备仍在主动拉低。", check: "断开从设备逐段测空闲电平，确认释放后 SDA/SCL 能恢复为高。" },
                { symptom: "时序看起来像乱码", cause: "SDA 在 SCL 高电平期间改变，或采样点与数据建立时间不匹配。", check: "按图检查每一位：低电平准备数据，高电平保持数据；只允许 START/STOP 在高电平改变。" },
                { symptom: "屏幕亮但内容错位", cause: "页地址、列地址、分辨率或字模排列不一致。", check: "先显示固定单点和边界线，再检查字符绘制。" },
                { symptom: "刷新时其他任务变慢", cause: "全屏刷新数据量大且采用阻塞 I²C。", check: "采用局部刷新、脏矩形或低频显示任务。" },
                { symptom: "乱码/花屏", cause: "命令和数据控制字节错误、字模编码不匹配或缓存并发修改。", check: "固定缓存内容抓包，逐个验证控制字节和发送长度。" }
            ],
            questions: [
                "I²C 的 ACK 是谁产生的？",
                "请在时序图上指出：主机何时释放 SDA、OLED 何时拉低 ACK，以及 SDA 的有效采样点。",
                "如果 SDA 配成推挽输出，为什么可能出现 ACK 失败甚至电气冲突？",
                "OLED 驱动和显示业务为什么要分开？",
                "作业：设计一个显示页面，把按键、ADC、UART 三种状态放在不同区域，并标出刷新周期。"
            ],
            transition: "到这里，输入、输出、时间、通信和显示已经可以组合成完整设备；回到课程总览，选择一个模块做综合实验。"
        }
    };

    function createElement(tag, className, text) {
        var element = document.createElement(tag);
        if (className) {
            element.className = className;
        }
        if (text !== undefined) {
            element.textContent = text;
        }
        return element;
    }

    function addList(parent, items, ordered) {
        var list = createElement(ordered ? "ol" : "ul");
        items.forEach(function (item) {
            list.appendChild(createElement("li", "", item));
        });
        parent.appendChild(list);
    }

    function addCode(parent, title, lines) {
        var wrapper = createElement("div", "code-container");
        var header = createElement("div", "code-header");
        header.appendChild(createElement("span", "", title));
        var pre = document.createElement("pre");
        var code = document.createElement("code");
        code.textContent = lines.join("\n");
        pre.appendChild(code);
        wrapper.appendChild(header);
        wrapper.appendChild(pre);
        parent.appendChild(wrapper);
    }

    function addCallout(parent, label, content, className) {
        var callout = createElement("div", className || "callout");
        callout.appendChild(createElement("strong", "", label));
        callout.appendChild(document.createTextNode(content));
        parent.appendChild(callout);
    }

    function renderGuide() {
        var body = document.body;
        var lectureId = body.getAttribute("data-lecture-id");
        var guide = guides[lectureId];
        var main = document.querySelector("main");
        if (!guide || !main || document.getElementById("lecture-guide")) {
            return;
        }

        var section = createElement("section", "section");
        section.id = "lecture-guide";
        var card = createElement("div", "section-card");
        section.appendChild(card);

        card.appendChild(createElement("h2", "section-title", guide.title));
        card.appendChild(createElement("p", "section-lead", guide.lead));
        addCallout(card, "教师开场：", guide.opening, "callout");

        var objectiveBlock = createElement("div", "info-card");
        objectiveBlock.appendChild(createElement("h3", "", "本节授课目标"));
        addList(objectiveBlock, guide.objectives, false);
        card.appendChild(objectiveBlock);

        card.appendChild(createElement("h3", "section-subtitle", "从底层到应用：建议按这条链路讲"));
        var layerGrid = createElement("div", "grid");
        guide.layers.forEach(function (layer) {
            var layerCard = createElement("div", "info-card");
            layerCard.appendChild(createElement("h3", "", layer.name));
            layerCard.appendChild(createElement("p", "", layer.talk));
            var focus = createElement("p", "");
            focus.appendChild(createElement("strong", "", "课堂检查："));
            focus.appendChild(document.createTextNode(layer.check));
            layerCard.appendChild(focus);
            addCode(layerCard, "板书/代码关键词", layer.code);
            layerGrid.appendChild(layerCard);
        });
        card.appendChild(layerGrid);

        var demo = createElement("div", "exercise-board");
        demo.appendChild(createElement("h3", "", "课堂演示顺序与验收现象"));
        addList(demo, guide.demo, true);
        card.appendChild(demo);

        card.appendChild(createElement("h3", "section-subtitle", "常见错误：按现象逐层定位"));
        var debugList = createElement("div", "debug-list");
        guide.troubleshooting.forEach(function (item) {
            var debug = createElement("div", "debug-item");
            debug.appendChild(createElement("strong", "", item.symptom));
            debug.appendChild(createElement("span", "", "原因：" + item.cause + " 检查：" + item.check));
            debugList.appendChild(debug);
        });
        card.appendChild(debugList);

        var question = createElement("div", "quiz");
        question.appendChild(createElement("h3", "", "课堂提问与课后作业"));
        addList(question, guide.questions, false);
        question.appendChild(createElement("div", "quiz-answer", "讲授建议：先让学生独立回答，再回到页面中的代码关键词逐项核对。"));
        card.appendChild(question);

        addCallout(card, "承上启下：", guide.transition, "callout success");
        main.appendChild(section);
    }

    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", renderGuide);
    } else {
        renderGuide();
    }
}());
