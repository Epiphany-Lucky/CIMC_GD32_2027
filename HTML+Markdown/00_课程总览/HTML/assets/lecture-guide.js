(function () {
    "use strict";

    /*
     * 讲授级补充内容。
     * 这里不替代课程正文，只把教师上课时最需要的“怎么讲、怎么演示、怎么验收”
     * 按页面锚点嵌入课程原本的讲解顺序；没有锚点时才在页面末尾兜底。页面通过
     * body[data-lecture-id] 选择对应课程。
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
                "能直接使用 DAC_PA4_SetValue 输出编码，并使用 ADC_GetDACReadbackValue 加 APP_ADC_CodeToVoltage 完成回读换算。"
            ],
            layers: [
                { name: "模拟引脚与资源", talk: "先看原理图和资源表。板载 VR1 接 PC0/ADC0 通道10；PA4 是 DAC0_OUT0；只有把 PA4 外接到 PC1，ADC1 通道11 才能完成 DAC 回读。", code: ["PC0 → ADC0 channel 10 → 板载电位器", "PA4 → DAC0_OUT0 → 输出电压", "PA4 外接 PC1 → ADC1 channel 11 → DAC 回读", "PC1 不是第二个板载模拟输入"], check: "为什么不能直接说“PC1 就是板上第二个 ADC 接口”？" },
                { name: "ADC 初始化结构体", talk: "底层需要配置模拟模式、ADC 时钟、分辨率、扫描/连续模式、外部触发、采样时间和 DMA 请求。结构体每个成员都对应一个采样行为。", code: ["adc_parameter_struct", "resolution = ADC_RESOLUTION_12B", "data_alignment = ADC_DATAALIGN_RIGHT", "external_trigger = TIMER3_CH3", "channel = ADC_CHANNEL_10 / ADC_CHANNEL_11"], check: "采样时间过短会怎样？为什么高阻源更需要关注采样时间？" },
                { name: "DMA 采样链路", talk: "TIMER3 CH3 触发 ADC 转换，ADC 转换完成发出 DMA 请求，DMA 将 12 位结果搬入内存。DMA1 CH0 用于板载 PC0，DMA1 CH2 用于 PC1 回读，不能与 USART0 DMA1 CH7 冲突。", code: ["TIMER3 CH3 → ADC trigger", "ADC0 → DMA1 CH0 → adc_pc0_buffer", "ADC1 → DMA1 CH2 → dac_readback_buffer", "采样频率由触发源决定"], check: "为什么不用主循环频繁读 ADC 来代替定时触发 DMA？" },
                { name: "DAC 与 V 单位 APP", talk: "DAC 底层输出 12 位编码；APP 层只保留有实际意义的电压换算。回读时直接调用 DAC/ADC 硬件接口，再用 APP_ADC_CodeToVoltage 转换为伏特浮点数。", code: ["DAC_PA4_SetValue(2048U);", "code = ADC_GetDACReadbackValue();", "voltage = APP_ADC_CodeToVoltage(code);", "APP_ADC_GetPC0Voltage();"], check: "为什么 12 位 ADC 的最大编码是 4095？参考电压变化会影响什么？" }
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
                { name: "APP 显示层", talk: "当前 APP_OLED 负责把“第几行显示什么”转换成稳定接口，并由应用决定什么时候刷新；真正的清屏和刷新动作直接复用 OLED 硬件接口。", code: ["APP_OLED_Init();", "APP_OLED_ShowLine16(0U, \"GD32 CIMC\");", "APP_OLED_ShowLine16(1U, \"OLED READY\");", "OLED_Refresh();"], check: "为什么显示刷新需要节流？" }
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

    /*
     * 详细化讲授数据：每门课都把“硬件怎样接通”和“函数怎样走完一圈”拆开。
     * 这些内容只描述当前课件涉及的工程接口，不替代课程正文中的完整源码。
     */
    var detailedGuides = {
        overview: {
            initialization: {
                analogy: "把整块开发板想成一座小工厂：System_Init() 是开厂流程，先接通总电源，再给每条生产线分配岗位，最后才允许员工开始工作。",
                resources: ["User：启动入口、1 ms 时基和主循环", "HardWare：时钟、GPIO、外设参数和原始读写", "Function：APP 业务、状态机和任务调度", "HeaderFiles：把各模块的公开接口接到一起"],
                steps: ["复位后进入 main()，先执行 System_Init()，不让业务函数在硬件尚未准备好时抢跑。", "按依赖顺序打开 SysTick、USART、LED、KEY、ADC/DAC、Flash 和 OLED。", "初始化结束后建立任务表，UsrFunction() 只负责按时间调用 APP 任务。", "最后用 LED、串口、OLED 和 ADC 回读分别验证输出、通信、显示和采样链路。"],
                structure: [
                    { name: "HardWare/模块", setting: "初始化函数 + 原始接口", meaning: "像设备说明书，只回答硬件怎样接通和怎样读写。" },
                    { name: "Function/APP_模块", setting: "任务、事件、状态机", meaning: "像车间调度员，决定什么时候做什么业务。" },
                    { name: "TASK_T", setting: "task_func / rate_ms / last_run", meaning: "把任务名称、周期和上次运行时间装进同一张任务卡。" }
                ],
                acceptance: ["main() 能进入 while(1)，并且 UsrFunction() 持续被调用。", "LED 初始化后可以由 APP_LED_Task() 改变状态。", "按键原始电平、串口发送、ADC 数值和 OLED 显示至少各完成一次独立验证。"]
            },
            functions: [
                { name: "main()", analogy: "像工厂总门卫：开厂时登记一次，之后不停巡视各个车间。", purpose: "建立系统，再进入永不结束的用户运行循环。", params: "无参数；返回值不会被使用。", steps: ["调用 System_Init()，把所有底层资源和 APP 初始状态准备好。", "进入 while (1)，不在 main() 里直接堆放 LED、按键和通信业务。", "每轮调用 UsrFunction()，把“现在该运行谁”的判断交给调度器。"], result: "函数通常不会返回；系统运行状态由外设和任务状态共同体现。", calls: "main() → System_Init()；main() → UsrFunction()。", errors: "把初始化放进 while(1) 会反复配置外设；把阻塞业务写进 main() 会让其他任务无法获得运行机会。" },
                { name: "System_Init()", analogy: "像开厂前的总配电柜：每一路电源和设备都按顺序合闸。", purpose: "完成系统时基、通信、输入、输出、存储和显示模块的初始化。", params: "无参数；具体波特率由 USART0_BAUDRATE_DEFAULT 等配置决定。", steps: ["先调用 systick_config()，让后续延时和周期判断有时间依据。", "初始化 USART0/USART1，再初始化 LED、KEY、ADC、DAC、Flash 和 OLED。", "调用 APP_Key_Init() 等应用初始化，清空事件队列和状态变量。", "用 sizeof(Scheduler_Task) / sizeof(TASK_T) 计算任务数量，避免手工写错。"], result: "各模块进入可用状态，任务表获得正确的 task_num。", calls: "System_Init() → 各 HardWare_Init() → APP 初始化。", errors: "初始化顺序颠倒、模块未登记到构建工程或头文件声明与定义不一致，都会让启动链断开。" },
                { name: "UsrFunction()", analogy: "像车间值班调度员：每次巡检时看任务卡，到了时间才叫对应工人工作。", purpose: "根据系统毫秒计数执行到期任务，避免每个 APP 自己写一套时间判断。", params: "无参数；使用全局任务表和 get_system_ms()。", steps: ["遍历 Scheduler_Task[]，读取当前 now_time。", "用 now_time - last_run 与 rate_ms 比较，判断任务是否到期。", "到期后先更新 last_run，再调用 task_func()。", "任务函数返回后继续检查下一项，不在调度器中理解具体业务。"], result: "一次调用可能运行 0 个、1 个或多个到期任务。", calls: "main() → UsrFunction() → APP_Key_Task()/APP_LED_Task()/RS485_Task()。", errors: "任务函数里长时间 delay 会拖慢所有任务；使用绝对时间相等判断会在系统计数跨越目标值时漏执行。" }
            ]
        },
        "gd32-project": {
            initialization: {
                analogy: "工程目录像一栋有门牌的实验楼：启动文件负责开门，HardWare 是设备间，Function 是实验室，工程配置决定哪些房间真正接入电源。",
                resources: ["启动文件与向量表", "GD32F4xx 芯片头文件和标准外设库", "User/main.c、systick.c", "HardWare、Function、HeaderFiles 和构建配置"],
                steps: ["复位入口设置栈和向量表，再跳入系统初始化。", "编译器通过头文件路径找到 GPIO、USART、DMA 等类型和宏。", "工程文件把每个 .c 加入编译，链接器再把函数定义拼成最终镜像。", "烧录后从 main() 验证“编译进去的代码”确实是“板上正在运行的代码”。"],
                structure: [
                    { name: ".h", setting: "声明、宏、类型", meaning: "像目录和合同，告诉调用者函数叫什么、参数是什么。" },
                    { name: ".c", setting: "函数实现和私有变量", meaning: "像车间内部，真正完成寄存器配置和业务动作。" },
                    { name: "工程文件", setting: "源文件、宏、头文件路径", meaning: "像施工清单，文件在磁盘上但未登记就不会被编译。" }
                ],
                acceptance: ["能从 main() 追到 Function.c，再追到 HardWare 和 APP 文件。", "故意移除一个源文件后能识别链接错误，恢复后能重新生成镜像。", "能说清编译错误、链接错误和烧录后运行错误分别发生在哪一层。"]
            },
            functions: [
                { name: "main()", analogy: "像项目的总入口，所有实验都从这扇门进入。", purpose: "建立运行环境并启动主循环。", params: "无参数。", steps: ["包含 HeaderFiles.h，获得系统和模块公开接口。", "调用 System_Init()，把初始化职责集中到 Function 层。", "进入 while(1)，反复执行 UsrFunction()。"], result: "返回值没有实际意义，通常不会退出。", calls: "启动代码 → main() → System_Init()/UsrFunction()。", errors: "main() 找不到通常与启动文件、链接脚本或函数命名有关，不要先去改 LED 业务。" },
                { name: "System_Init()", analogy: "像实验课开始前的器材点名：每件仪器都要确认已经接上。", purpose: "集中调用底层初始化，让主循环只面对已经准备好的模块。", params: "无参数。", steps: ["按依赖关系配置时间基准和外设。", "调用 APP 初始化函数建立应用状态。", "计算任务数量并保存到调度器使用的变量。"], result: "返回后系统可进入用户运行阶段。", calls: "Function.c 内部调用 User、HardWare 和 Function/APP 接口。", errors: "把业务代码全部塞进 System_Init() 会让初始化和运行时职责混淆。" },
                { name: "UsrFunction()", analogy: "像实验室值班表：它不做实验，只按照时间表叫人做实验。", purpose: "把任务周期和任务函数连接起来。", params: "无参数。", steps: ["获取当前毫秒时间。", "逐项检查任务是否到期。", "更新时间戳并调用任务函数。"], result: "完成一轮调度后返回 main()。", calls: "main() 每轮调用一次。", errors: "工程能编译但任务没动作时，先检查任务表是否被登记、task_num 是否正确。" }
            ]
        },
        systick: {
            initialization: {
                analogy: "SysTick 像实验室墙上的节拍器：每响一次就记下 1 ms，所有模块都用同一把尺子量时间。",
                resources: ["内核时钟 SystemCoreClock", "SysTick 重装载寄存器", "SysTick 中断向量", "volatile 毫秒计数与短延时计数"],
                steps: ["根据内核时钟计算 1 ms 对应的计数次数，装入重载值。", "打开 SysTick 计数器、时钟源和中断。", "每次 SysTick_Handler() 到来时增加系统毫秒计数。", "主循环通过 get_system_ms() 读取时间，业务不直接操作 SysTick 寄存器。"],
                structure: [
                    { name: "reload", setting: "SystemCoreClock / 1000 - 1", meaning: "把高速内核时钟切成 1 ms 一格；减一来自计数到 0 的行为。" },
                    { name: "g_system_ms", setting: "volatile uint32_t", meaning: "中断和主循环共享的总秒表，volatile 防止编译器缓存旧值。" },
                    { name: "delay_count", setting: "毫秒倒计数", meaning: "像厨房计时器，只负责记剩余时间，不在中断里执行复杂任务。" }
                ],
                acceptance: ["get_system_ms() 连续读取时数值单调增加。", "用 GPIO 翻转测得 1 ms 节拍，周期误差在设计允许范围内。", "delay_1ms() 阻塞时，能说明它与非阻塞时间差的区别。"]
            },
            functions: [
                { name: "systick_config()", analogy: "像给节拍器上发条并设定每一拍的长度。", purpose: "配置 SysTick，使芯片每 1 ms 进入一次中断。", params: "无参数，使用当前 SystemCoreClock。", steps: ["读取当前内核时钟频率。", "计算 1 ms 重载值并写入 SysTick 配置。", "打开计数器、使用内核时钟并使能中断。"], result: "硬件开始提供系统公共时间基准。", calls: "System_Init() → systick_config()。", errors: "系统时钟变化后不重新配置会导致所有 delay、任务周期和超时判断一起变快或变慢。" },
                { name: "SysTick_Handler()", analogy: "像每隔 1 ms 敲一次钟的钟童：只记账，不替各个车间干活。", purpose: "在中断上下文更新时间变量和短延时状态。", params: "由中断向量自动调用，无业务参数。", steps: ["进入中断后增加系统毫秒计数。", "调用 delay_decrement() 或更新相应倒计时。", "快速退出，让 CPU 回到被打断的主循环。"], result: "时间状态被更新，主循环下次读取时能看到新时间。", calls: "SysTick 硬件 → SysTick_Handler()。", errors: "在这里刷新 OLED、发送 DMA 或遍历大数组会延长中断，造成系统抖动和丢数据。" },
                { name: "get_system_ms()", analogy: "像把墙上秒表当前读数抄给调度员。", purpose: "向 APP 和调度器提供统一的当前毫秒值。", params: "无参数。", steps: ["读取由中断更新的全局计数。", "按 uint32_t 返回当前值。", "调用者用时间差而不是等待某个绝对时刻。"], result: "返回当前系统毫秒计数。", calls: "UsrFunction()、按键状态机和超时逻辑调用。", errors: "把返回值和目标时间直接比较，会在主循环运行间隔较大时漏掉事件。" }
            ]
        },
        scheduler: {
            initialization: {
                analogy: "任务调度器像公交站时刻表：每条线路有自己的发车间隔，但所有线路共用同一个时钟。",
                resources: ["1 ms 系统时基", "TASK_T 任务控制块", "Scheduler_Task[] 任务数组", "主循环中的 UsrFunction()"],
                steps: ["定义任务函数指针、周期和上次运行时间。", "系统初始化时把任务放入任务数组，并计算 task_num。", "主循环不断读取 get_system_ms()，对每个任务做到期判断。", "任务运行后更新 last_run，不把具体业务规则写进调度器。"],
                structure: [
                    { name: "task_func", setting: "void (*)(void)", meaning: "任务的门牌号，告诉调度器到时间要叫哪个函数。" },
                    { name: "rate_ms", setting: "10/500/1000 ms", meaning: "这条线路的发车间隔，也就是任务运行周期。" },
                    { name: "last_run", setting: "上次运行时间", meaning: "调度器上次打卡的位置，用于计算是否到站。" }
                ],
                acceptance: ["10 ms、500 ms 和 1000 ms 任务能够各自按周期运行。", "一个任务暂时不运行时，不影响其他任务继续调度。", "把阻塞 delay 加入任务后能观察到其他任务被拖慢。"]
            },
            functions: [
                { name: "UsrFunction()", analogy: "像站务员逐条查看发车牌，到了时间就放行一辆车。", purpose: "遍历任务表并运行到期任务。", params: "无参数。", steps: ["读取一次当前时间。", "对每个任务计算 now_time - last_run。", "达到 rate_ms 后先更新时间，再调用任务函数。", "继续检查剩余任务，最后返回主循环。"], result: "完成一轮非抢占式调度。", calls: "main() → UsrFunction()。", errors: "同一轮执行过多长任务会产生延迟；调度器不具备自动抢占能力。" },
                { name: "APP_Key_Task()", analogy: "像每 10 ms 到站的巡检员，只看按键电平并推进状态机。", purpose: "周期调用按键应用层，让原始电平变成稳定事件。", params: "无参数，按键原始状态由 KEY.c 读取。", steps: ["读取 PE7~PE11 的原始电平。", "更新消抖/单击/双击/长按状态。", "把完成的事件放入事件队列，等待业务层取走。"], result: "按键事件可被 APP_Key_GetEvent() 读取。", calls: "UsrFunction() → APP_Key_Task() → key_read_raw()。", errors: "没有周期调用时，按键会停留在初始状态；周期太长会增加响应延迟。" },
                { name: "APP_LED_Task()", analogy: "像每 500 ms 到站的灯光管理员，按业务状态更新六路灯。", purpose: "把应用状态交给 LED 底层显示。", params: "无参数，使用 APP 层保存的 LED 状态。", steps: ["判断当前业务是否需要更新灯态。", "准备六路状态数组。", "调用 led_disp() 输出到 PD10~PD15。"], result: "LED 状态按任务周期呈现在板上。", calls: "UsrFunction() → APP_LED_Task() → led_disp()。", errors: "把闪烁 delay 写进任务会阻塞按键和 RS485；LED 驱动只应负责输出电平。" }
            ]
        },
        "low-power": {
            initialization: {
                analogy: "低功耗像让工厂夜间停机：关掉不必要的机器，但要留下一个闹钟和一扇能开门的门。",
                resources: ["PMU 低功耗模式", "RTC 唤醒计时器", "EXTI/NVIC 唤醒链路", "USART、OLED、ADC、Flash 的睡前收尾与醒后恢复"],
                steps: ["先停止或等待完正在发送的通信，避免最后几个字节还在半路。", "配置 RTC 唤醒周期，清除旧的 RTC/EXTI 标志并打开中断。", "关闭不需要的 SysTick/外设活动，再执行 __WFI() 或 PMU 睡眠函数。", "唤醒后判断是普通唤醒还是待机复位，再按模式恢复时钟、外设和任务基准。"],
                structure: [
                    { name: "PMU 模式", setting: "sleep/deepsleep/standby", meaning: "决定关闭多少设备，以及唤醒后是返回原地还是重新启动。" },
                    { name: "RTC 唤醒参数", setting: "时钟分频 + wakeup_ticks", meaning: "把“睡几秒”换算成 RTC 计数器能理解的节拍。" },
                    { name: "EXTI/NVIC", setting: "EXTI_22、RTC_WKUP_IRQn", meaning: "像门铃线路：RTC 产生事件，EXTI 传递，NVIC 负责叫醒 CPU。" }
                ],
                acceptance: ["电流表读数明显低于正常运行状态。", "RTC 到时后能恢复任务，且不会因为旧标志立即重复唤醒。", "待机模式唤醒后能重新建立时钟并重新初始化外设。"]
            },
            functions: [
                { name: "low_power_rtc_prepare()", analogy: "像睡前设闹钟：先擦掉旧闹钟，再拨好新时间，最后把门铃接通。", purpose: "配置 RTC 唤醒源和对应 EXTI/NVIC 中断。", params: "rtc_seconds：希望睡眠的秒数。", steps: ["打开 PMU/备份域访问并关闭旧唤醒配置。", "清除 RTC_WAKEUP、EXTI 旧标志，避免一进入睡眠就被旧事件叫醒。", "根据 RTC 时钟和分频计算 wakeup_ticks。", "设置唤醒计数器、使能 RTC 中断、EXTI 和 NVIC。"], result: "RTC 具备在指定时间产生唤醒请求的条件。", calls: "sleep_mode1/2/3() → low_power_rtc_prepare()。", errors: "不清除旧标志会出现“刚睡下就醒”；秒数换算错误会导致唤醒时间偏差。" },
                { name: "sleep_mode1()", analogy: "像暂时关灯但保留门卫：CPU 睡着，唤醒后从原来的流程继续。", purpose: "进入普通 Sleep 模式，并在 RTC/外部中断到来后返回。", params: "rtc_seconds：睡眠时长。", steps: ["等待 USART0 发送完成，保证日志完整。", "调用 low_power_rtc_prepare()，关闭不必要的 SysTick 中断。", "配置 PMU sleep 并执行 __WFI()。", "返回后清理 RTC 唤醒配置，恢复正常的系统节拍。"], result: "函数返回后仍在原任务流程继续执行。", calls: "low_power_task() → sleep_mode1()。", errors: "进入前没有等待 DMA/串口完成会截断数据；醒后不恢复时基会让任务周期失真。" },
                { name: "sleep_mode3_check_wakeup()", analogy: "像值班员查看门卫记录：确认这次开门到底是闹钟、按键还是复位。", purpose: "读取待机唤醒标志，为重新初始化和业务恢复提供原因。", params: "无参数。", steps: ["检查 PMU standby/reset wakeup 标志。", "清除已经消费的标志，避免下次判断混入旧记录。", "把唤醒原因交给 main() 或低功耗业务状态机。"], result: "返回唤醒原因或更新全局恢复状态。", calls: "复位启动 → main() → sleep_mode3_check_wakeup()。", errors: "把待机唤醒当成普通函数返回会漏掉“系统重新启动”这条路径。" }
            ]
        },
        bootloader: {
            initialization: {
                analogy: "Bootloader 像机场安检和登机口：先检查行李是否合法，再决定让哪架飞机起飞。",
                resources: ["启动区、APP 区、升级暂存区和备份区", "USART/RS485 通信", "片上 Flash 擦写控制器", "CRC、升级参数和回滚标志"],
                steps: ["启动后先初始化最小通信、时基和 Flash 访问能力。", "读取升级参数和复位原因，判断是否进入升级模式。", "检查 APP 向量表栈地址、入口地址、大小和 CRC。", "APP 有效则关闭不必要状态并跳转；无效或收到升级命令则进入接收/安装状态机。"],
                structure: [
                    { name: "分区地址", setting: "BOOT/APP/STAGING/BACKUP", meaning: "像仓库货架，决定哪段地址存什么，任何擦写都不能越界。" },
                    { name: "BootParam_t", setting: "命令、版本、大小、CRC、状态", meaning: "升级流程的快递单，掉电后仍能知道上次做到哪一步。" },
                    { name: "状态枚举", setting: "NORMAL/UPDATE/INSTALL/ROLLBACK", meaning: "把复杂升级过程拆成可恢复的几个房间。" }
                ],
                acceptance: ["无升级请求时能跳转到有效 APP。", "收到错误包时能返回错误并保持原 APP 不被破坏。", "掉电恢复测试中，状态和 CRC 能阻止半包程序被启动。"]
            },
            functions: [
                { name: "Boot_AppIsValid()", analogy: "像机场安检：看登机牌、行李重量和防伪码，不合格就不放行。", purpose: "判断 APP 镜像是否具备可启动条件。", params: "无参数，读取固定 APP 区地址。", steps: ["读取 APP 向量表第一项作为初始栈指针，检查是否落在 SRAM 范围。", "读取复位入口地址，检查是否落在 APP 地址范围。", "根据镜像大小计算 CRC，与保存的 CRC 比较。", "全部通过才返回 true。"], result: "返回 APP 是否可安全启动。", calls: "Boot_Task()、安装完成后的复核流程调用。", errors: "只检查入口地址而不校验 CRC，可能把损坏镜像当成有效程序。" },
                { name: "Boot_JumpToApp()", analogy: "像把机场控制权交给另一架飞机：先清场、换导航，再把舵交出去。", purpose: "关闭 Bootloader 运行环境并跳到 APP 的复位入口。", params: "无参数，使用 APP 起始地址的向量表。", steps: ["读取 APP 栈顶和入口地址。", "关闭中断、清理外设状态并设置 VTOR 指向 APP 向量表。", "设置 MSP，执行屏障指令保证寄存器状态生效。", "调用 APP 入口函数，理论上不再返回。"], result: "CPU 开始执行 APP 的启动代码。", calls: "只有 Boot_AppIsValid() 通过后才允许调用。", errors: "未设置 VTOR 会让 APP 中断仍指向 Bootloader；未设置 MSP 会导致栈立即异常。" },
                { name: "Boot_Install()", analogy: "像把暂存仓的新货验收后搬到正式货架：先备份，再清空，再搬运，最后复核。", purpose: "把暂存区的升级包安全安装到 APP 区。", params: "无参数，使用升级参数和暂存区数据。", steps: ["检查包头、长度和 CRC，确认暂存区内容完整。", "保存回滚信息并标记 INSTALLING。", "按分区擦除 APP 区，再按写入粒度复制新镜像。", "重新计算 APP CRC，成功后标记完成并触发复位。"], result: "返回安装成功/失败，失败时保留回滚依据。", calls: "Boot_Update() → Boot_Install() → Boot_FlashErase()/Boot_FlashWrite()。", errors: "擦除范围越界、跳过包头处理错误或写后不校验，都会造成不可启动 APP。" }
            ]
        },
        rtc: {
            initialization: {
                analogy: "RTC 像一块独立的机械手表：CPU 可以睡觉，但表仍由自己的时钟源继续走。",
                resources: ["备份域访问", "LXTAL/IRC40K 时钟源", "RTC 预分频与计数器", "RTC 日历、闹钟或唤醒中断"],
                steps: ["打开备份域写权限，选择 RTC 时钟源并等待时钟稳定。", "设置预分频，让较快的时钟变成 1 Hz 或课程需要的节拍。", "配置日期/时间寄存器或计数器，并清理旧标志。", "需要闹钟时再配置比较值、EXTI 和 NVIC，最后打开 RTC。"],
                structure: [
                    { name: "时钟源", setting: "LXTAL/IRC40K", meaning: "决定手表走时的基准；频率稳定性会影响时间准确度。" },
                    { name: "预分频", setting: "async/sync prescaler", meaning: "像齿轮箱，把高频振荡转换成适合计时的慢节拍。" },
                    { name: "RTC 时间结构", setting: "年/月/日/时/分/秒", meaning: "把连续计数翻译成人能读懂的日历字段。" }
                ],
                acceptance: ["设置一个已知时间后读取结果一致。", "等待一段真实时间，秒字段按预期递增。", "配置闹钟后只在目标时间产生一次中断，旧标志不会重复触发。"]
            },
            functions: [
                { name: "rtc_init()", analogy: "像第一次给手表装电池并校时。", purpose: "建立 RTC 时钟源、分频和初始时间。", params: "时间结构体或初始化配置。", steps: ["打开备份域和 RTC 外设时钟。", "选择并等待 RTC 时钟源稳定。", "写入预分频和初始时间，等待同步完成。", "清除状态标志并退出初始化模式。"], result: "RTC 可以持续计时。", calls: "System_Init() 或低功耗初始化流程调用。", errors: "备份域未解锁时写入会无效；未等待同步就读取可能得到旧值。" },
                { name: "rtc_get_time()", analogy: "像从手表上读当前时分秒，而不是让 CPU 自己猜时间。", purpose: "读取 RTC 当前时间并转换为应用层结构。", params: "输出时间结构体指针。", steps: ["读取 RTC 计数或日历寄存器。", "按硬件格式拆出秒、分、时等字段。", "必要时处理跨日/跨月进位。", "把结果写入调用者提供的结构体。"], result: "输出一份稳定的时间快照。", calls: "显示、日志和协议时间戳业务调用。", errors: "多寄存器读取没有按芯片要求锁存或重读，可能读到跨秒的混合数据。" },
                { name: "RTC_WKUP_IRQHandler()", analogy: "像闹钟响起时按掉铃声并留下“我醒过”的记录。", purpose: "处理 RTC 唤醒中断，清理标志并通知业务。", params: "无参数，由 NVIC 调用。", steps: ["检查 RTC_WAKEUP 标志。", "清除 RTC 和 EXTI 对应标志。", "设置唤醒事件标志，不在中断里刷新屏幕或发送长报文。"], result: "主循环可以根据事件标志恢复工作。", calls: "RTC → EXTI → NVIC → RTC_WKUP_IRQHandler()。", errors: "只清 RTC 不清 EXTI 会反复进中断；在中断中做复杂业务会破坏唤醒时序。" }
            ]
        },
        "sd-fatfs": {
            initialization: {
                analogy: "SD 卡像一座仓库，SPI/SDIO 是运输通道，FATFS 是仓库管理员；先把通道打通，管理员才有办法找到文件。",
                resources: ["SD 卡供电与检测", "SDIO 或 SPI 引脚和复用", "DMA/中断（若工程启用）", "FATFS 磁盘、文件对象和工作区"],
                steps: ["配置卡接口时钟、GPIO 复用、片选/检测引脚和总线速度。", "执行卡上电、复位和识别，确认卡返回合法响应。", "初始化 FATFS 工作区并挂载逻辑盘。", "文件操作前检查挂载结果，关闭文件并同步缓存后再移除卡。"],
                structure: [
                    { name: "总线配置", setting: "时钟、模式、位宽、速度", meaning: "像货车车道规则，双方必须使用同一种运输方式。" },
                    { name: "FATFS 对象", setting: "FATFS / FIL / FRESULT", meaning: "分别像仓库、打开的文件和操作回执。" },
                    { name: "扇区参数", setting: "sector size/count", meaning: "管理员必须知道仓库按多大的格子组织，才能定位文件。" }
                ],
                acceptance: ["插卡后能识别容量和卡类型。", "挂载成功后创建、写入、读取并关闭一个测试文件。", "拔卡或写满时能观察到明确错误，而不是静默继续写。"]
            },
            functions: [
                { name: "TF_ManagedInit()", analogy: "像仓库开门前的点检：通道、电源、货架和管理员全部就位。", purpose: "完成 SD 卡底层和 FATFS 挂载。", params: "通常无参数或使用设备配置。", steps: ["初始化 GPIO/总线和卡接口。", "发送识别命令，等待卡进入传输状态。", "初始化 FATFS 对象并调用挂载接口。", "根据 FRESULT 返回成功或记录失败原因。"], result: "返回文件系统是否可用。", calls: "System_Init() 或存储 APP 初始化调用。", errors: "卡已插入但挂载失败时，要区分物理通信失败和文件系统损坏。" },
                { name: "f_open()", analogy: "像向管理员申请一把文件钥匙：路径、模式和返回回执都要核对。", purpose: "按路径和模式打开或创建文件。", params: "FIL 指针、路径、读写模式。", steps: ["检查磁盘是否已挂载。", "解析路径并查找目录项。", "按模式创建、覆盖或追加文件。", "把文件对象和返回状态交给应用。"], result: "成功返回 FR_OK，并得到可用 FIL 对象。", calls: "日志/配置业务 → f_open() → 底层磁盘读写。", errors: "未挂载就打开、忘记检查返回值或文件对象生命周期错误，会让后续写入失效。" },
                { name: "f_write()/f_read()", analogy: "像把货物装进/取出仓库：每次操作都要核对实际搬运数量。", purpose: "完成文件数据读写并报告实际字节数。", params: "FIL 指针、缓冲区、请求长度、实际长度指针。", steps: ["根据文件当前位置计算要访问的簇和扇区。", "调用磁盘层完成扇区读写。", "更新文件指针和 FAT 信息。", "比较实际字节数与请求长度，再决定是否成功。"], result: "返回 FRESULT，实际长度用于判断短读/短写。", calls: "APP 存储任务 → f_write/f_read → disk_read/disk_write。", errors: "只看返回值不看实际长度、写完不 f_sync/f_close 或断电时缓存未落盘，都会造成数据不完整。" }
            ]
        },
        "spi-flash": {
            initialization: {
                analogy: "SPI Flash 像一个只会听命令的仓库：CS 是点名铃，SCK 是节拍，MOSI 是你说的话，MISO 是仓库的回答。",
                resources: ["SPI1：PB12 CS、PB13 SCK、PB14 MISO、PB15 MOSI", "GD25Q40E 状态寄存器和 JEDEC ID", "4 KB 扇区、256 B 页和地址范围", "HardWare/FLASH 与 APP_FLASH 的分层接口"],
                steps: ["打开 SPI1/GPIO 时钟，配置四根引脚和 CS 默认高电平。", "设置 SPI 主机模式、时钟极性/相位、位宽和分频。", "拉低 CS 发送读 ID 命令，确认连接到目标 Flash。", "后续每次写入遵循写使能—命令地址—等待忙结束—读回验证。"],
                structure: [
                    { name: "CS", setting: "空闲高，事务低", meaning: "像仓库门铃；拉低表示开始一笔完整命令，拉高表示结束。" },
                    { name: "FLASH_Status", setting: "OK/BUSY/ERROR", meaning: "像操作回执，不能把“命令发出”误认为“内部写完”。" },
                    { name: "地址边界", setting: "4 KB sector / 256 B page", meaning: "擦除和页编程都有边界，跨界必须由上层拆分。" }
                ],
                acceptance: ["FLASH_ReadID() 读到与 GD25Q40E 对应的 JEDEC ID。", "擦除后读回为 0xFF，写入后读回数据逐字节一致。", "跨页写入时数据不覆盖下一页，忙状态等待完成后再读。"]
            },
            functions: [
                { name: "FLASH_Init()", analogy: "像把仓库门、传送带和管理员都开机。", purpose: "初始化 SPI1 和 Flash 片选，使后续命令可以可靠传输。", params: "无参数，使用固定硬件映射。", steps: ["打开 GPIO/SPI1 时钟并配置 PB12~PB15。", "把 CS 拉高，避免上电时误触发命令。", "配置 SPI 参数并清理状态。", "必要时读取 ID 作为连线自检。"], result: "底层 Flash 命令接口可用。", calls: "System_Init() → FLASH_Init()。", errors: "CS 默认低、SPI 模式不匹配或 MISO/MOSI 接反，会表现为 ID 错误或全 0xFF。" },
                { name: "FLASH_EraseSector()", analogy: "像清空一个 4 KB 货架，不能只把新货直接盖在旧货上。", purpose: "发送扇区擦除命令并等待内部擦除完成。", params: "address：扇区内地址，函数按扇区边界处理。", steps: ["检查地址范围并执行写使能。", "拉低 CS，发送擦除命令和 24 位地址。", "拉高 CS，轮询状态寄存器 BUSY 位。", "等待完成后返回状态。"], result: "目标扇区被擦为 0xFF 或返回错误。", calls: "APP_FLASH_Write() 或应用显式擦除调用。", errors: "没有先擦除就把 0 写成 1、地址越界或忙时立即读写，都会得到错误数据。" },
                { name: "FLASH_PageProgram()", analogy: "像一次只允许装满一页货架，超过页尾的货要交给下一次运输。", purpose: "在一个页边界内编程一段数据。", params: "address、data、length；长度不能跨当前 256 B 页。", steps: ["检查地址、指针和长度。", "执行写使能，发送页编程命令、地址和数据。", "结束 CS 事务并等待 BUSY 清零。", "返回编程结果，由上层决定是否读回校验。"], result: "当前页的数据被写入，返回 FLASH_Status。", calls: "APP_FLASH_Write() 分页调用。", errors: "跨页直接写会回卷覆盖页首；没有检查 length 可能发生缓冲区或地址错误。" },
                { name: "APP_FLASH_Write()", analogy: "像总仓库管理员：发现一车货跨页时，主动拆成几车，再交给底层页写函数。", purpose: "提供面向应用的跨页写入封装，不重复实现 SPI 命令细节。", params: "address、data、length。", steps: ["检查数据指针、长度和 Flash 地址范围。", "计算当前页剩余空间，取本次可写的 chunk。", "调用 FLASH_PageProgram() 写入 chunk。", "推进地址和数据指针，直到全部完成或出现错误。"], result: "返回整体写入状态。", calls: "应用 → APP_FLASH_Write() → FLASH_PageProgram()。", errors: "把 APP 层和硬件层重复写一遍会造成接口漂移；写入前仍需由应用明确安排擦除。" }
            ]
        },
        "gd32-bottom": {
            initialization: {
                analogy: "GD32 底层结构体像一张设备登记表：每个字段不是装饰，而是最后会落到某个寄存器位上。",
                resources: ["RCU 时钟控制", "GPIO_InitPara、USART 参数、DMA 参数等配置结构体", "外设基地址指针", "枚举、宏和位操作函数"],
                steps: ["先找到外设实例和对应 RCU 时钟，模块没上电就没有可配置的寄存器。", "配置 GPIO 模式、输出类型、速度、上下拉和复用编号。", "填充外设结构体，再调用库函数批量写入寄存器。", "打开外设使能，最后用读回状态或实际引脚电平验收。"],
                structure: [
                    { name: "periph", setting: "GPIOA/USART0/DMA...", meaning: "设备的门牌号，决定函数最终操作哪一组寄存器。" },
                    { name: "init_struct", setting: "模式、速度、方向、复用", meaning: "像设备采购单，集中描述配置，避免散落的魔法数字。" },
                    { name: "enable", setting: "rcu_periph_clock_enable()/外设使能", meaning: "先通电再调参数；顺序错了，配置可能写不进去或行为不完整。" }
                ],
                acceptance: ["能把一个结构体字段对应到芯片手册中的寄存器位。", "能区分 GPIO 普通输出和复用功能输出。", "能用逻辑分析仪/万用表/串口/LED 验证结构体配置的实际结果。"]
            },
            functions: [
                { name: "rcu_periph_clock_enable()", analogy: "像给实验模块插上电源插头，没插电就谈不上调旋钮。", purpose: "打开指定外设的时钟供电。", params: "外设时钟枚举，如 RCU_GPIOA、RCU_USART0。", steps: ["根据枚举定位 RCU 控制寄存器。", "置位对应时钟使能位。", "等待硬件稳定后让后续初始化访问外设寄存器。"], result: "外设获得工作时钟。", calls: "各 HardWare_Init() 的第一批动作。", errors: "忘记开时钟时，GPIO/USART 初始化表面执行但硬件没有响应。" },
                { name: "gpio_init()", analogy: "像给每个引脚分配岗位：门卫、传送带、传感器或普通开关。", purpose: "按照 GPIO 初始化结构体设置引脚工作模式。", params: "端口、模式、速度、上下拉、引脚掩码。", steps: ["选择目标端口和要配置的 bit。", "写入模式、输出类型、速度、上下拉等字段。", "若为复用模式，再写入 AF 编号。", "读取/测量引脚确认电平和功能已生效。"], result: "引脚具备预期的输入、输出或复用行为。", calls: "LED/KEY/USART/ADC/OLED 等底层初始化调用。", errors: "端口写对但 pin mask 写错、复用号不对或上下拉与电路有效电平相反，是最常见的底层错误。" },
                { name: "外设初始化函数", analogy: "像把一台机器的模式旋钮、速度旋钮和启动按钮全部调好。", purpose: "把结构体参数转换为一个可运行的外设实例。", params: "通常是 baudrate、外设句柄或固定板级配置。", steps: ["打开外设时钟。", "配置关联 GPIO 和复用。", "填写数据宽度、方向、波特率、DMA 请求等结构体字段。", "调用外设库初始化并使能，最后清理标志。"], result: "形成从引脚到外设寄存器的完整硬件链路。", calls: "System_Init() → HardWare 模块初始化。", errors: "只看函数名不看内部顺序，会忽略“时钟—引脚—结构体—使能”四步缺一不可。" }
            ]
        },
        "gpio-led": {
            initialization: {
                analogy: "LED 初始化像给六盏灯安装开关：先给 GPIOD 通电，再把 PD10~PD15 设置成推挽输出，最后给出默认灭灯电平。",
                resources: ["GPIOD 时钟", "PD10、PD11、PD12、PD13、PD14、PD15", "推挽输出、输出速度、上下拉", "六路状态数组 ucLed[6] 和 led_disp()"],
                steps: ["打开 GPIOD 时钟，确保端口寄存器可访问。", "把 PD10~PD15 配置为 GPIO 输出，而不是复用输入。", "设置输出类型、速度和初始电平，避免上电瞬间乱闪。", "APP 层修改 ucLed[] 后调用 led_disp()，底层只负责把数组映射到六根引脚。"],
                structure: [
                    { name: "gpio_mode", setting: "GPIO_MODE_OUTPUT", meaning: "把引脚从“听别人说话”切换成“自己驱动电平”。" },
                    { name: "gpio_otype", setting: "推挽输出", meaning: "高低电平都由芯片主动驱动，适合板载 LED 输出。" },
                    { name: "ucLed[6]", setting: "六路逻辑状态", meaning: "像六个灯的控制面板，业务只改状态，驱动负责落到 PD10~PD15。" }
                ],
                acceptance: ["逐路写 0/1，确认 PD10~PD15 与板上 LED 对应。", "确认 LED 的亮灭有效电平，避免把“写 1”误讲成“必然点亮”。", "APP_LED_Task() 修改状态时，硬件层没有出现业务判断。"]
            },
            functions: [
                { name: "LED_Init()", analogy: "像一次性安装六个墙壁开关并把所有灯先关掉。", purpose: "初始化六路 LED 使用的 GPIO。", params: "无参数，使用固定 PD10~PD15。", steps: ["打开 GPIOD 时钟。", "组合六个 LED 引脚掩码。", "填写 GPIO 输出模式、推挽类型、速度和上下拉。", "写入默认电平，避免初始化期间出现不确定状态。"], result: "六根 LED 引脚进入可控输出状态。", calls: "System_Init() → LED_Init()。", errors: "引脚掩码少一位会导致某一路永远不变；初始电平错误会造成上电闪烁。" },
                { name: "led_disp()", analogy: "像把控制面板上的六个开关逐个拨到真实墙壁开关上。", purpose: "将六路逻辑状态输出到 LED 引脚。", params: "led_state：至少包含六路状态的 uint8_t 数组指针。", steps: ["检查/约定数组中每一位对应的 LED 顺序。", "按板级有效电平把逻辑状态转换成 GPIO SET/RESET。", "依次更新 PD10~PD15。"], result: "LED 的物理亮灭与状态数组同步。", calls: "APP_LED_Task() 或其他应用输出逻辑调用。", errors: "数组顺序与引脚顺序不一致会出现“按键控制错灯”；不要在驱动里加入闪烁计时。" },
                { name: "APP_LED_Task()", analogy: "像灯光管理员：决定什么时候亮、什么时候灭，但不亲自拧寄存器。", purpose: "按应用状态和任务周期更新 LED 显示。", params: "无参数。", steps: ["根据事件、状态或计数更新 ucLed[]。", "调用 led_disp(ucLed)。", "返回调度器，不用 delay 阻塞系统。"], result: "业务状态被可视化为六路 LED。", calls: "UsrFunction() → APP_LED_Task() → led_disp()。", errors: "APP 层直接操作 GPIO 会破坏硬件/应用分层；使用阻塞延时会影响 KEY 和 RS485。" }
            ]
        },
        key: {
            initialization: {
                analogy: "按键输入像五个门铃：平时由上拉电阻把线路拉到 1，按下后开关把线路接地变成 0；底层只负责听门铃电平。",
                resources: ["GPIOE 时钟", "PE7、PE8、PE9、PE10、PE11", "输入模式、内部上拉、低电平有效", "KEY.c 原始读取 + APP_KEY 结构体状态机"],
                steps: ["打开 GPIOE 时钟。", "把 PE7~PE11 设置为输入并打开内部上拉。", "确认释放时读到 1、按下时读到 0。", "APP_Key_Task() 周期读取原始位图，再做软件消抖、单击、双击、长按和组合键判断。"],
                structure: [
                    { name: "gpio_mode", setting: "输入模式", meaning: "引脚变成耳朵，只采样外部电平，不主动往线上推高/推低。" },
                    { name: "pull", setting: "GPIO_PUPD_PULLUP", meaning: "松手时给线路一个确定的 1，避免输入悬空乱跳。" },
                    { name: "APP_KEY_BUTTON_T", setting: "stable/raw/counters/flags", meaning: "像按键的病历卡，记录当前稳定状态、计时和已经产生的事件。" }
                ],
                acceptance: ["串口打印原始位图，确认 PE7~PE11 释放为 1、按下为 0。", "快速按下/松开时只产生一次稳定事件。", "双击、长按和组合键只在 APP 状态机中实现，KEY.c 不保存业务事件。"]
            },
            functions: [
                { name: "Key_Init()", analogy: "像给五个门铃接好上拉电阻，并把线路接到正确的门牌。", purpose: "初始化 PE7~PE11 为低电平有效的按键输入。", params: "无参数，使用原理图固定引脚。", steps: ["打开 GPIOE 时钟。", "组合 PE7~PE11 引脚掩码。", "设置输入模式、内部上拉和必要的速度参数。", "初始化后读取一次，确认默认释放状态。"], result: "原始按键电平可以稳定被 GPIO 读取。", calls: "System_Init() → Key_Init()。", errors: "改成下拉却仍按低电平有效会让逻辑反转；误用 PA0 唤醒键也会和普通五路按键混淆。" },
                { name: "key_read_raw()", analogy: "像门卫只报“哪几个门铃正在按下”，不判断这是单击还是双击。", purpose: "读取五路按键的原始电平并整理成位图。", params: "无参数。", steps: ["读取 GPIOE 输入寄存器。", "提取 PE7~PE11 对应位。", "根据低电平有效约定转换为统一的按下位图。", "返回位图供 APP 层采样。"], result: "返回原始按键掩码，bit0~bit4 对应五个按键。", calls: "APP_Key_Task() → key_read_raw()。", errors: "把原始 0 直接当成“单击事件”会把抖动和持续按下混为一谈。" },
                { name: "APP_Key_Task()", analogy: "像按键裁判：每次哨响采样一次，等状态稳定后再宣布单击、双击或长按。", purpose: "周期推进结构体状态机并产生按键事件。", params: "无参数；事件通过队列和 APP_Key_GetEvent() 输出。", steps: ["读取当前 raw_mask，并与上一次采样/稳定状态比较。", "软件消抖确认状态持续稳定，再记录按下和释放时间。", "按时间窗口区分单击、双击和长按，按位统计组合键。", "把事件写入队列，业务层稍后读取。"], result: "输出结构化 APP_KEY_EVENT_T，不直接控制 LED。", calls: "UsrFunction() → APP_Key_Task() → APP_Key_GetEvent()。", errors: "任务周期不稳定、事件队列未清空或把组合键按位掩码写错，会造成重复事件和漏事件。" },
                { name: "APP_Key_GetEvent()", analogy: "像业务窗口取号：按键裁判已经把结果放在柜台，应用来取走一张事件单。", purpose: "从事件队列取出一个已确认的按键事件。", params: "event：输出事件结构体指针。", steps: ["检查 event 指针和队列是否为空。", "读取队头事件并推进读索引。", "返回是否成功取到事件。"], result: "成功时 event 包含类型、键值/组合掩码和时间信息。", calls: "APP 业务或 LED/协议任务调用。", errors: "传入空指针、取出后不消费或队列容量不足会让事件丢失。" }
            ]
        },
        uart: {
            initialization: {
                analogy: "UART 初始化像给两条道路划线：USART0 是板内调试道路，USART1 是 RS485 外部道路；DMA 是把整车货物交给运输队，不让 CPU 一字节一字节搬。",
                resources: ["USART0：PA9 TX、PA10 RX、AF7、115200 8N1", "USART1：PA2 TX、PA3 RX、AF7、115200 8N1", "RS485 DE：PA1，低接收高发送", "USART0 DMA1 CH7、USART1 DMA0 CH6、DMA_SUBPERI4"],
                steps: ["打开 GPIOA、USART 和对应 DMA 时钟。", "配置 PA9/PA10、PA2/PA3 的复用 AF7；PA1 配为 DE 输出并默认接收。", "填写 USART 波特率、字长、停止位、校验和方向等结构体字段。", "配置 DMA 内存到外设、8 位、递增内存、发送完成标志，再使能 USART 和 DMA 请求。"],
                structure: [
                    { name: "USART 参数", setting: "baudrate/8N1/no flow control", meaning: "像道路通行规则，双方必须使用相同速度和车道格式。" },
                    { name: "DMA 参数", setting: "memory → USART_DATA，8 bit，memory increment", meaning: "像搬运清单：数据从哪里来、送到哪里、搬几件、地址是否前进。" },
                    { name: "DE", setting: "PA1：高发送，低接收", meaning: "RS485 收发器的方向开关，发送前开门，最后一个字节发完再关门。" }
                ],
                acceptance: ["USART0 能轮询发送并接收字节。", "USART0_DMA_Send() 忙时拒绝重复启动，完成后 busy 清零。", "USART1 DMA 发送时 PA1 先变高，DMA 和 USART 真正发送完成后再恢复低电平。"]
            },
            functions: [
                { name: "USART0_Init()", analogy: "像给调试串口铺轨：先把 PA9/PA10 接到 USART0，再统一双方通信速度。", purpose: "初始化 USART0 的 GPIO、串口参数和 TX DMA。", params: "baudrate：通信波特率，如 115200U。", steps: ["打开 GPIOA/USART0/DMA 时钟。", "将 PA9/PA10 配置为 AF7。", "填写 8 位数据、无校验、1 停止位、收发方向和 baudrate。", "初始化 USART0 TX DMA 并打开 DMA 请求，最后使能 USART。"], result: "USART0 可轮询收发，也可通过 DMA 发送。", calls: "System_Init() → USART0_Init()。", errors: "PA9/PA10 复用号错误或上位机参数不一致会导致乱码；只使能 DMA 不使能 USART DMA 请求也不会搬数据。" },
                { name: "USART1_Init()", analogy: "像给 RS485 站点接入总线：PA2/PA3 是数据线，PA1 是方向扳手。", purpose: "初始化 USART1 和 RS485 DE 控制，同时准备 USART1 TX DMA。", params: "无参数，使用固定 115200 8N1 配置。", steps: ["配置 PA2/PA3 AF7 和 PA1 DE 输出。", "将 DE 置低，让收发器默认处于接收状态。", "填写 USART1 参数并使能外设。", "配置 DMA0 CH6、DMA_SUBPERI4 作为发送通道。"], result: "RS485 接口处于安全接收状态，发送路径已经准备好。", calls: "System_Init() → USART1_Init()。", errors: "DE 默认高会占用总线；TX DMA 通道或 DMA 子外设映射错误会表现为串口完全无波形。" },
                { name: "USART0_DMA_Send()", analogy: "像把一整箱货交给传送带：CPU 只登记起点和数量，DMA 负责逐字节搬运。", purpose: "非阻塞启动 USART0 的 TX DMA 发送。", params: "data：发送缓冲区；length：发送字节数。", steps: ["检查 data、length 和当前 busy 状态。", "清除 DMA 标志，设置内存地址、外设地址和传输数量。", "置 busy，打开 DMA 通道和 USART DMA 发送请求。", "DMA 发送完成后清标志、关闭通道并清 busy。"], result: "启动成功返回 1，忙或参数错误返回 0。", calls: "My_Printf() → USART0_DMA_Send()。", errors: "发送缓冲区必须在 DMA 完成前保持有效；不能把局部数组释放后仍交给 DMA。" },
                { name: "USART1_DMA_Send()", analogy: "像 RS485 发送员：先把方向扳到发送，再让传送带搬货，最后等最后一位真正离开总线才收回方向。", purpose: "通过 DMA 发送 RS485 数据并自动控制 DE。", params: "data：发送缓冲区；length：发送字节数。", steps: ["检查参数和 busy，拒绝空数据或重入。", "调用 RS485_DE_SetTransmit()，PA1 拉高。", "启动 DMA0 CH6，把数据送入 USART1。", "DMA 传输完成后还要等待 USART TC，确认移位寄存器为空。", "清 busy 并调用 RS485_DE_SetReceive()，PA1 拉低。"], result: "发送完成后总线恢复接收状态。", calls: "RS485_Printf() → USART1_DMA_Send()。", errors: "只等 DMA 计数归零就拉低 DE，最后一个字节可能还没发完；这会截断帧尾。" },
                { name: "My_Printf()/RS485_Printf()", analogy: "像两个窗口：一个给调试电脑递送字符串，一个给 RS485 总线递送字符串；窗口不搬货，DMA 运输队才搬。", purpose: "做字符串长度检查并调用对应硬件发送接口。", params: "string：以 \\0 结尾的字符串。", steps: ["检查空指针并计算字符串长度。", "拒绝空字符串或超出 uint16_t 的长度。", "My_Printf 调 USART0_DMA_Send，RS485_Printf 调 USART1_DMA_Send。", "把底层启动结果返回给调用者。"], result: "返回发送是否成功启动。", calls: "APP 业务 → My_Printf()/RS485_Printf() → USART DMA。", errors: "把 printf 格式化参数直接传给只接受字符串的接口会编译失败；忙时要由上层安排重试或等待。" }
            ]
        },
        protocol: {
            initialization: {
                analogy: "协议像快递单：UART/RS485 只是运输车，协议负责写清目的地址、长度、内容和校验，收件人才能判断包裹是否完整。",
                resources: ["USART1 PA2/PA3 与 PA1 DE", "DMA 发送路径", "接收缓存、帧长度和状态机", "帧头、地址、命令、长度、数据、CRC/校验和"],
                steps: ["先初始化 RS485 物理层，确保方向控制和串口波特率正确。", "准备接收缓存和帧解析状态，不在中断里做完整协议业务。", "发送时组帧、校验并调用 USART1_DMA_Send()。", "接收时按字节推进状态机，长度满足后校验，再把命令交给 APP。"],
                structure: [
                    { name: "帧头/帧尾", setting: "固定魔数或结束条件", meaning: "像快递单的条形码，帮助接收方找到包裹边界。" },
                    { name: "长度字段", setting: "payload length", meaning: "告诉解析器还要等多少字节，避免把下一帧误当当前帧。" },
                    { name: "CRC/校验", setting: "计算域 + 结果", meaning: "像防伪码，确认传输过程中内容没有被破坏。" }
                ],
                acceptance: ["抓取总线波形，确认 DE、帧头、长度、数据和校验顺序。", "故意修改一个字节，接收端能拒绝错误帧。", "连续发送多帧时，上一帧结束不会污染下一帧。"]
            },
            functions: [
                { name: "Protocol_BuildFrame()", analogy: "像按照快递模板装箱：先贴地址和标签，再放货物，最后盖防伪章。", purpose: "把业务数据组织成一帧可发送的协议数据。", params: "地址、命令、payload、长度、输出缓冲区。", steps: ["写入帧头、设备地址和命令。", "写入长度字段并复制 payload。", "对规定范围计算 CRC/校验和。", "写入校验结果和帧尾，返回总长度。"], result: "输出一段连续帧缓冲区和有效长度。", calls: "协议 APP → Protocol_BuildFrame() → RS485_Printf()/USART1_DMA_Send()。", errors: "长度字段与实际复制字节数不一致、CRC 计算范围错位，是最常见的协议错误。" },
                { name: "Protocol_ParseByte()", analogy: "像分拣员逐件验货：先等条形码，再按长度收货，最后验防伪码。", purpose: "按字节驱动接收状态机，识别一帧是否完成。", params: "data：新收到的一个字节。", steps: ["在等待帧头状态识别起始字节。", "依次接收地址、命令、长度和 payload，更新索引。", "收到完整校验字段后计算并比较 CRC。", "成功则生成完整帧事件，失败则丢弃并回到等待帧头。"], result: "返回空闲/接收中/成功/错误等状态。", calls: "USART 接收任务 → Protocol_ParseByte()。", errors: "长度越界、状态重置不完整或错误帧未丢弃，会造成后续帧整体错位。" },
                { name: "RS485_Printf()", analogy: "像把已经封好的包裹交给带方向扳手的司机。", purpose: "把协议或状态字符串交给 RS485 DMA 发送。", params: "字符串指针。", steps: ["检查字符串和长度。", "调用 USART1_DMA_Send()，由硬件层控制 DE。", "根据返回值决定是否重试或等待。"], result: "返回 DMA 是否成功启动。", calls: "协议响应 → RS485_Printf() → USART1_DMA_Send()。", errors: "协议层直接操作 PA1 会绕过硬件层的发送完成保护；发送忙时必须有明确的排队策略。" },
                { name: "Protocol_HandleFrame()", analogy: "像收件窗口：验收合格的包裹才拆开，根据命令交给对应业务。", purpose: "把解析完成的帧转换为业务动作或响应。", params: "完整帧结构体/缓冲区。", steps: ["检查地址是否属于本机。", "根据命令分发到读、写或控制分支。", "检查参数范围，执行 APP 业务。", "构造成功/错误响应并发送。"], result: "产生业务状态变化和协议响应。", calls: "Protocol_ParseByte() 成功 → Protocol_HandleFrame()。", errors: "未检查长度和参数就执行写操作，会把通信错误放大成硬件或存储错误。" }
            ]
        },
        adda: {
            initialization: {
                analogy: "ADC/DAC 像一座双向翻译站：ADC 把 PC0 上的连续电压翻译成 0~4095 的数字，DAC 再把数字翻译回 PA4 的电压。",
                resources: ["PC0：板载 VR1 的 ADC0 通道 10", "PA4：DAC0_OUT0，12 位输出", "PC1：仅在 PA4 外接回 PC1 时用于 ADC1 通道 11 回读", "ADC DMA、TIMER3 触发和 APP_ADC 电压换算"],
                steps: ["打开 ADC、GPIO、DAC、DMA 和 TIMER3 所需时钟。", "PC0 配成模拟输入，PA4 配成 DAC 模拟输出；若做回读，再确认 PA4 与 PC1 外部连线。", "设置 ADC 分辨率、采样时间、触发源和 DMA 目标缓冲区。", "设置 DAC 触发/输出缓冲和初始编码，最后用 APP 层把编码换算成浮点电压。"],
                structure: [
                    { name: "ADC 通道", setting: "PC0 → ADC0 channel 10", meaning: "告诉采样器去哪个“模拟插座”取电压；PC0 是板载接口，不要随意换成 PC1。" },
                    { name: "DAC 编码", setting: "0~4095", meaning: "12 位刻度盘，0 接近 0 V，4095 接近参考电压。" },
                    { name: "DMA/TIMER3", setting: "触发采样并搬运结果", meaning: "像自动取样员，按固定节拍取数，不让 CPU 每次亲自搬 ADC 结果。" }
                ],
                acceptance: ["转动 VR1 时 ADC_GetPC0Value() 编码随之变化。", "DAC_PA4_SetValue() 改变 PA4 输出，读回通道接线正确时 ADC 回读随之变化。", "APP_ADC_CodeToVoltage() 输出单位为 V 的浮点数，超过 4095 的输入被限制。"]
            },
            functions: [
                { name: "ADC_Init()", analogy: "像给采样员安排工位、取样瓶和工作节拍。", purpose: "初始化板载 PC0 ADC 以及需要的采样/DMA 链路。", params: "无参数，使用板级固定通道。", steps: ["打开 ADC 和 GPIO 模拟输入时钟。", "配置 PC0/必要回读通道为模拟模式。", "设置分辨率、采样时间、触发源和 DMA 目标。", "使能 ADC 后开始连续或触发采样。"], result: "ADC 原始编码可以通过 ADC_GetPC0Value() 等接口读取。", calls: "System_Init() → ADC_Init()。", errors: "把 PC0 当成数字输入会得到错误采样；没有外接 PA4→PC1 时不能把 PC1 当板载第二个接口。" },
                { name: "DAC_PA4_Init()", analogy: "像给电压输出旋钮安装刻度盘，并把 PA4 接到模拟输出通道。", purpose: "初始化 PA4/DAC0_OUT0。", params: "无参数。", steps: ["打开 DAC 和 GPIOA 时钟。", "把 PA4 设置为模拟模式，避免数字输入输出干扰。", "配置 DAC 通道、触发方式和输出缓冲。", "写入初始编码，建立确定的输出电压。"], result: "PA4 可以输出 12 位 DAC 电压。", calls: "System_Init() → DAC_PA4_Init()。", errors: "PA4 同时被配置成普通 GPIO 会失去 DAC 功能；初始化值未定义会造成上电电压跳变。" },
                { name: "DAC_PA4_SetValue()", analogy: "像拧一个 4096 格的电子旋钮：写入数字刻度，PA4 输出相应模拟电平。", purpose: "更新 PA4 的 DAC 输出编码。", params: "value：0~4095 的 12 位编码。", steps: ["将输入值限制在 DAC 数据寄存器允许范围。", "把编码写入 DAC 数据保持寄存器。", "按配置的触发方式让输出更新。"], result: "PA4 输出电压随编码改变。", calls: "应用直接调用 HardWare/DAC 接口，不再增加重复 APP 转发。", errors: "超出 12 位范围、把 mV 当编码写入或 PA4 未接到回读通道，都会导致验证结果错误。" },
                { name: "APP_ADC_CodeToVoltage()", analogy: "像把 ADC 的刻度读数翻译成电压单位：4095 格对应参考电压 3.3 V。", purpose: "将 12 位 ADC 编码换算成伏特浮点数。", params: "adc_code：0~4095 的原始编码。", steps: ["若编码大于 4095，先限制到满量程。", "执行 code × 3.3 / 4095 的比例换算。", "返回 float 电压值，不在底层 ADC 驱动里混入显示或协议逻辑。"], result: "返回以 V 为单位的浮点值。", calls: "APP_ADC_GetPC0Voltage() 或 DAC 回读业务调用。", errors: "把 4096 当分母、把 mV 和 V 混用或忘记限制异常编码，会造成量程和显示错误。" }
            ]
        },
        oled: {
            initialization: {
                analogy: "软件 I²C OLED 像两个人共用一条黑板线：SCL 是节拍器，SDA 是数据线；双方只能把线拉低，松手后靠上拉电阻恢复高电平。",
                resources: ["PB8：SCL，PB9：SDA", "GPIO 开漏输出与外部/板载上拉", "SSD1306 初始化命令、显存缓冲和刷新函数", "APP_OLED 行显示、数字显示和页面业务"],
                steps: ["打开 GPIOB 时钟，将 PB8/PB9 配成开漏输出并确认释放时为高。", "发送 I²C START、设备地址和 OLED 初始化命令。", "设置显示方向、对比度、寻址模式并清空显存。", "APP 层写入显存后统一调用 OLED_Refresh()，不要每写一个字符都刷新整屏。"],
                structure: [
                    { name: "开漏", setting: "只能主动拉低，释放即高阻", meaning: "像把手从黑板线上拿开，不能强推高电平，避免主机和 OLED 同时对拉。" },
                    { name: "SCL/SDA", setting: "PB8/PB9 + 上拉", meaning: "SCL 管节拍，SDA 管数据；高电平由上拉完成，低电平由当前设备拉低。" },
                    { name: "显存缓冲", setting: "写缓冲 → OLED_Refresh()", meaning: "像先在草稿纸画完，再一次性把整页内容贴到屏幕。" }
                ],
                acceptance: ["逻辑分析仪能看到 START、8 bit 数据、ACK 和 STOP 对齐。", "SDA 在 SCL 高电平期间保持稳定，只有 START/STOP 允许改变。", "初始化后 OLED 清屏，APP 写入一行文字并刷新后能正确显示。"]
            },
            functions: [
                { name: "OLED_Init()", analogy: "像给显示器通电、选择工作模式并告诉它屏幕坐标怎么解释。", purpose: "初始化 PB8/PB9 软件 I²C 和 OLED 控制器。", params: "无参数。", steps: ["配置 GPIO 开漏和初始释放状态。", "按时序发送 OLED 复位/电荷泵/寻址/对比度等命令。", "清空显存并关闭/打开显示控制。", "返回后等待 APP 写入显示内容。"], result: "OLED 控制器进入可接收显示数据的状态。", calls: "APP_OLED_Init() → OLED_Init()。", errors: "GPIO 推挽会造成总线争用；命令顺序或控制字节错误会导致屏幕不亮或显示错位。" },
                { name: "I2C_Start()/I2C_Stop()", analogy: "像开会前敲门和散会关门：START 宣布一次会话开始，STOP 宣布总线释放。", purpose: "产生软件 I²C 的起始和停止条件。", params: "无参数，直接控制 PB8/PB9。", steps: ["START：先让 SCL 为高，再让 SDA 从高变低，最后拉低 SCL。", "STOP：先保持 SCL 为低，把 SDA 拉低；释放 SCL 为高后再释放 SDA，让 SDA 低到高。", "两者都必须遵守 SCL 高电平期间 SDA 的特殊变化规则。"], result: "OLED 能识别一笔 I²C 事务的边界。", calls: "OLED_WR_Byte() → I2C_Start()/I2C_Stop()。", errors: "SDA/SCL 顺序颠倒会把普通数据误判成 START/STOP；没有释放总线会导致下一次事务卡死。" },
                { name: "Send_Byte()", analogy: "像沿着八个格子依次递送一位位货物：先送最高位，SCL 高电平时让接收方取货。", purpose: "通过软件 I²C 发送一个字节并等待从机 ACK。", params: "dat：待发送的 8 位数据。", steps: ["从 bit7 到 bit0 依次设置 SDA。", "每一位先准备数据，再释放/拉低 SCL 形成时钟脉冲。", "发送完 8 位后释放 SDA，把第 9 个时钟交给 OLED 拉低 ACK。", "根据 ACK 结果决定本次字节是否被接收。"], result: "一个完整字节和 ACK 周期被发送。", calls: "OLED_WR_Byte() → Send_Byte()。", errors: "在 SCL 高电平中途改变 SDA、ACK 时主机仍强推高或位序反了，都会造成地址/命令错误。" },
                { name: "OLED_Refresh()", analogy: "像把画好的草稿整页搬到真正的电子屏上，搬完后屏幕才看到新内容。", purpose: "把显存缓冲区逐页写入 OLED 控制器。", params: "无参数，使用全局显存缓冲。", steps: ["逐页设置页地址和列地址。", "发送数据控制字节和当前页的显存数据。", "每页完成后重复 I²C 事务，直到整屏传输结束。", "返回 APP，等待下一次刷新。"], result: "屏幕显示与显存缓冲同步。", calls: "APP_OLED_ShowLine*/APP_OLED_ShowNumber() → OLED_Refresh()。", errors: "刷新频率过高会占用主循环；坐标越界、显存页地址错误或在传输中修改缓冲区会造成撕裂。" }
            ]
        }
    };

    /* UART 第一批源码级讲授样板：把一次发送从 APP 一直追到 PA9 波形。 */
    var sourceFlowGuides = {
        uart: {
            title: "源码级流程：USART0 TX DMA 一次发送到底发生了什么",
            lead: "这部分不把 DMA 说成一句“自动发送”。我们沿着当前工程真实源码走一遍：字符串怎样进入 APP，怎样变成内存地址和传输数量，DMA 怎样把数据送进 USART0 数据寄存器，以及为什么 DMA 完成后还必须继续检查 USART0 的 TC 标志。",
            hardwareFlow: ["APP My_Printf()", "USART0_DMA_Send()", "DMA1 CH7", "USART0 DATA", "PA9 TX"],
            functions: [
                {
                    name: "My_Printf()",
                    file: "Function/APP_UART.c",
                    signature: "uint8_t My_Printf(const char *string)",
                    analogy: "它像发送窗口的收件员：先确认包裹地址和重量有效，再把字符串的起始地址与长度交给 DMA 运输队；它自己不搬运每一个字节。",
                    source: [
                        "uint8_t My_Printf(const char *string)",
                        "{",
                        "    uint32_t length;",
                        "",
                        "    if (string == 0)",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    length = (uint32_t)strlen(string);",
                        "    if ((length == 0U) || (length > 0xFFFFU))",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    return USART0_DMA_Send((const uint8_t *)string, (uint16_t)length);",
                        "}"
                    ],
                    flow: [
                        { title: "进入函数：接收字符串首地址", condition: "调用者传入一个以 \\0 结束的字符串指针。", action: "函数没有复制字符串，也没有创建新的发送缓冲区，只把 string 保存为后续长度计算和 DMA 使用的入口。", state: "此时 DMA 尚未启动，原字符串所在内存必须在发送完成前保持有效。", next: "进入空指针检查。" },
                        { title: "第一道门：检查 string 是否为空", condition: "当 string == 0 时，调用者没有提供有效内存地址。", action: "立即返回 0U，不调用 strlen()，避免访问无效地址。", state: "没有产生任何 USART/DMA 动作，发送请求被拒绝。", next: "只有 string 非空时才计算长度。" },
                        { title: "计算传输数量：strlen() 不包含终止符", condition: "string 非空。", action: "strlen() 从首地址开始逐字节查找 \\0，得到真正需要发送的字符数量；终止符只用于 CPU 判断字符串结束，不发送到串口。", state: "length 变成 DMA 需要的“搬运次数”，而不是字符串数组容量。", next: "进入长度范围检查。" },
                        { title: "第二道门：确认 length 能放入 uint16_t", condition: "length == 0U 或 length > 0xFFFFU。", action: "空字符串没有有效数据，过长字符串无法放进 USART0_DMA_Send() 的 16 位 length 参数，函数返回 0U。", state: "DMA 仍未启动，调用者可以根据返回值决定丢弃、拆包或稍后重试。", next: "只有长度合法时才进入硬件层。" },
                        { title: "交接给硬件层：指针转换和长度传递", condition: "string 非空且长度位于 1~65535。", action: "把 char 指针转换为 uint8_t 指针，把长度转换为 uint16_t，再调用 USART0_DMA_Send()。", state: "APP 层的任务结束；后续是否忙、DMA 是否完成、TC 是否置位由 USART 硬件层负责。", next: "返回 USART0_DMA_Send() 的启动结果。" }
                    ],
                    branches: [
                        { symptom: "string == 0", result: "返回 0U；没有读取内存，没有产生串口波形。" },
                        { symptom: "length == 0U 或超过 0xFFFFU", result: "返回 0U；说明请求没有进入 DMA，不代表硬件发送失败。" },
                        { symptom: "参数合法但 USART0 DMA 正忙", result: "由 USART0_DMA_Send() 返回 0U；上层需要保留数据并重试，不能覆盖正在发送的缓冲区。" },
                        { symptom: "参数合法且 DMA 空闲", result: "进入 USART0_DMA_Send()，返回 1U 只表示发送已经启动。" }
                    ],
                    verification: ["传入 NULL，确认函数返回 0，PA9 没有波形。", "传入空字符串，确认函数返回 0。", "传入 Hello world!，观察函数返回 1，并在串口助手看到 13 个字符而不是多出的 \\0。", "在 DMA 忙时再次调用，确认第二次调用不会覆盖第一次发送缓冲区。"]
                },
                {
                    name: "USART0_DMA_Send()",
                    file: "HardWare/USART/USART.c",
                    signature: "uint8_t USART0_DMA_Send(const uint8_t *data, uint16_t length)",
                    analogy: "它像给传送带装货：先确认货物地址和传送带空闲，再关掉旧配置、清理旧回执、登记新货物地址和数量，最后同时打开 USART 请求和 DMA 通道。",
                    source: [
                        "uint8_t USART0_DMA_Send(const uint8_t *data, uint16_t length)",
                        "{",
                        "    if ((data == 0) || (length == 0U))",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    if (USART0_DMA_IsBusy() != 0U)",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    dma_channel_disable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);",
                        "    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_DISABLE);",
                        "    usart0_dma_clear_flags();",
                        "    dma_memory_address_config(USART0_TX_DMA,",
                        "                              USART0_TX_DMA_CHANNEL,",
                        "                              DMA_MEMORY_0,",
                        "                              (uint32_t)data);",
                        "    dma_transfer_number_config(USART0_TX_DMA,",
                        "                               USART0_TX_DMA_CHANNEL,",
                        "                               length);",
                        "",
                        "    usart_flag_clear(USART0, USART_FLAG_TC);",
                        "    s_usart0_dma_tx_busy = 1U;",
                        "    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);",
                        "    dma_channel_enable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);",
                        "",
                        "    return 1U;",
                        "}"
                    ],
                    flow: [
                        { title: "进入函数：接收数据起点和数量", condition: "APP 已经完成字符串检查，传入 data 和 length。", action: "data 表示 DMA 从内存哪里取第一个字节，length 表示总共搬运多少个 8 位数据。", state: "DMA 通道可能还保留上一笔传输的状态，因此不能直接打开。", next: "先做参数检查。" },
                        { title: "步骤 1：拒绝无效数据", condition: "data == 0 或 length == 0U。", action: "返回 0U，函数在这里结束，不访问 DMA 寄存器，也不改变 busy。", state: "硬件保持原状；调用者知道本次发送没有启动。", next: "参数有效才检查通道是否空闲。" },
                        { title: "步骤 2：确认上一笔传输是否结束", condition: "调用 USART0_DMA_IsBusy()。它会读取软件 busy、DMA 错误/完成标志以及 USART TC。", action: "如果仍在发送，返回 0U；这样新的 data 不会覆盖 DMA 正在读取的旧缓冲区。", state: "同一个 DMA1 CH7 在同一时刻只服务一笔发送。", next: "只有 IsBusy() 返回 0 才能重新装载 DMA。" },
                        { title: "步骤 3：关闭旧 DMA 通道", condition: "确认 DMA 空闲或上一笔已经由 IsBusy() 收尾。", action: "dma_channel_disable() 先关掉 DMA1 CH7，防止配置内存地址和数量时仍有 DMA 请求进入。", state: "传送带停止，接下来可以安全修改装货单。", next: "关闭 USART 到 DMA 的请求源。" },
                        { title: "步骤 4：关闭 USART DMA 发送请求", condition: "DMA 通道已经关闭。", action: "usart_dma_transmit_config(...DISABLE) 暂时切断 USART0 对 DMA 的请求。", state: "USART0 即使有发送事件，也不会在配置中途要求 DMA 取数。", next: "清理 DMA 历史回执。" },
                        { title: "步骤 5：清理上一笔 DMA 标志", condition: "旧标志可能来自上一笔完成、半传输或错误。", action: "usart0_dma_clear_flags() 清除 FEE、SDE、TAE、HTF 和 FTF，避免新传输一启动就被误判为完成或错误。", state: "DMA 状态回到干净起点，但还没有装入本次 data。", next: "写入本次内存地址。" },
                        { title: "步骤 6：把 data 变成 DMA 内存起始地址", condition: "DMA 通道关闭、历史标志清空。", action: "dma_memory_address_config() 将 data 指针写入 DMA_MEMORY_0；DMA 从这个地址读取第一个字节。", state: "DMA 知道“货物放在哪个仓库”，并且内存地址递增由初始化时的 memory_inc 决定。", next: "写入传输数量。" },
                        { title: "步骤 7：写入 length", condition: "内存起始地址已经登记。", action: "dma_transfer_number_config() 写入 length，DMA 每完成一次外设传输就减少剩余数量，归零时产生 FTF。", state: "DMA 知道“要搬几件货”，但请求链路仍未打开。", next: "清除 USART0 的 TC。" },
                        { title: "步骤 8：清除 USART TC", condition: "DMA 地址和数量已经准备好。", action: "清除 USART_FLAG_TC，把“上一次发送完成”与“本次发送完成”分开。", state: "后续只有本次数据真正移出 USART 发送器，TC 才能重新表示完成。", next: "设置软件 busy。" },
                        { title: "步骤 9：设置 busy 软件门闩", condition: "本次硬件参数已经完整装载。", action: "s_usart0_dma_tx_busy = 1U，阻止其他调用者在本次传输结束前重入同一通道。", state: "软件层宣布“发送已经占用 USART0 TX DMA”。", next: "打开 USART DMA 请求。" },
                        { title: "步骤 10：闭合请求链路并启动", condition: "busy 已置 1，DMA 地址和数量有效。", action: "先使能 USART0 TX DMA 请求，再使能 DMA1 CH7；USART 请求到来后，DMA 从 data 取 8 位数据写入 USART0 DATA。", state: "数据开始沿 `内存 → DMA1 CH7 → USART0 DATA → PA9 TX` 流动。", next: "返回启动成功。" },
                        { title: "步骤 11：返回 1U", condition: "DMA 通道已经打开。", action: "return 1U 表示启动配置成功，不等待整帧发送结束。", state: "调用者可以回到主循环，但 data 缓冲区在 busy 清零前不能释放或改写。", next: "后续由 USART0_DMA_IsBusy() 轮询完成。" }
                    ],
                    branches: [
                        { symptom: "data == 0 或 length == 0U", result: "在第 1 步直接返回 0U，DMA 不会启动。" },
                        { symptom: "USART0_DMA_IsBusy() != 0U", result: "在第 2 步直接返回 0U，旧传输保持不动，新数据必须等待。" },
                        { symptom: "配置成功并打开 DMA", result: "返回 1U；这是“启动成功”，不是“物理发送完成”。" },
                        { symptom: "DMA 后续出现错误标志", result: "下一次调用 USART0_DMA_IsBusy() 时进入错误收尾路径，清理通道并释放 busy。" }
                    ],
                    verification: ["用示波器观察 PA9：调用返回后才出现串口波形。", "在 dma_channel_enable() 前后打印 busy，确认启动前为 0、启动后为 1。", "观察 DMA1 CH7 的传输数量从 length 递减到 0，但不要把这一步当作 TC 完成。", "在发送过程中修改 data 缓冲区，观察串口内容变化，说明 DMA 直接读取调用者提供的内存。"]
                },
                {
                    name: "USART0_DMA_IsBusy()",
                    file: "HardWare/USART/USART.c",
                    signature: "uint8_t USART0_DMA_IsBusy(void)",
                    analogy: "它像运输调度员的三道验收：先看传送带有没有故障，再看货物是否搬完，最后确认最后一件货是否真的离开了 USART 发射口。三道都通过，才允许下一车进场。",
                    source: [
                        "uint8_t USART0_DMA_IsBusy(void)",
                        "{",
                        "    if (s_usart0_dma_tx_busy == 0U)",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    if ((dma_flag_get(USART0_TX_DMA,",
                        "                      USART0_TX_DMA_CHANNEL,",
                        "                      DMA_FLAG_FEE) != RESET) ||",
                        "        (dma_flag_get(USART0_TX_DMA,",
                        "                      USART0_TX_DMA_CHANNEL,",
                        "                      DMA_FLAG_SDE) != RESET) ||",
                        "        (dma_flag_get(USART0_TX_DMA,",
                        "                      USART0_TX_DMA_CHANNEL,",
                        "                      DMA_FLAG_TAE) != RESET))",
                        "    {",
                        "        usart0_dma_tx_finish();",
                        "        return 0U;",
                        "    }",
                        "",
                        "    if (dma_flag_get(USART0_TX_DMA,",
                        "                     USART0_TX_DMA_CHANNEL,",
                        "                     DMA_FLAG_FTF) == RESET)",
                        "    {",
                        "        return 1U;",
                        "    }",
                        "",
                        "    if (usart_flag_get(USART0, USART_FLAG_TC) == RESET)",
                        "    {",
                        "        return 1U;",
                        "    }",
                        "",
                        "    usart0_dma_tx_finish();",
                        "    return 0U;",
                        "}"
                    ],
                    flow: [
                        { title: "入口先看软件 busy", condition: "s_usart0_dma_tx_busy == 0U。", action: "直接返回 0U，说明软件记录中没有正在进行的 USART0 DMA 发送。", state: "不读取后面的 DMA/USART 标志，避免把空闲状态误解释为正在发送。", next: "busy 为 1 时才进入硬件完成判断。" },
                        { title: "第一道验收：检查 DMA 错误标志", condition: "FEE、SDE 或 TAE 任意一个为 SET。", action: "调用 usart0_dma_tx_finish()：关闭 USART DMA 请求、关闭 DMA1 CH7、清理所有 DMA 标志、把 busy 清零。", state: "本次发送按错误结束，调用者得到 0U；旧通道被收回，下一次可以重新启动。", next: "没有错误才检查 DMA FTF。" },
                        { title: "第二道验收：检查 DMA FTF", condition: "DMA_FLAG_FTF == RESET。", action: "返回 1U，表示 DMA 还没有把 length 个数据全部写入 USART0 DATA。", state: "内存中仍有数据未交给 USART，data 缓冲区绝对不能复用。", next: "只有 FTF 置位才检查 USART TC。" },
                        { title: "第三道验收：检查 USART TC", condition: "DMA FTF 已经置位，但 USART_FLAG_TC == RESET。", action: "返回 1U。DMA 已经没有数据可搬，但 USART 可能仍在发送最后一个字节的停止位。", state: "此时如果释放/覆盖缓冲区或切换总线方向，物理帧尾可能被破坏。", next: "TC 置位才执行最终收尾。" },
                        { title: "最终收尾：关闭请求并释放 busy", condition: "DMA FTF 和 USART TC 都已置位。", action: "调用 usart0_dma_tx_finish()，关闭请求和通道、清除历史标志、把 busy 清零。", state: "DMA1 CH7 和 USART0 TX 发送资源重新可用。", next: "返回 0U，告诉调用者发送链路已经完整结束。" }
                    ],
                    branches: [
                        { symptom: "busy == 0", result: "返回 0U；空闲，不代表刚刚完成错误。" },
                        { symptom: "DMA 错误标志置位", result: "先收尾再返回 0U；本次传输按异常结束。" },
                        { symptom: "DMA FTF 未置位", result: "返回 1U；数据还没全部进入 USART0 DATA。" },
                        { symptom: "DMA FTF 已置位但 USART TC 未置位", result: "返回 1U；DMA 已结束，串口物理发送尚未结束。" },
                        { symptom: "FTF 和 TC 都置位", result: "执行最终收尾并返回 0U；下一次发送可以安全使用 DMA1 CH7。" }
                    ],
                    verification: ["发送长字符串时分别观察 DMA 传输计数和 PA9，确认计数归零早于最后一个停止位结束。", "在 DMA FTF 已置位、TC 未置位的窗口检查 busy，确认仍为 1。", "等待 busy 变为 0 后再复用发送缓冲区，确认串口帧尾不丢失。", "人为制造 DMA 错误标志，确认函数会关闭通道、清标志并释放 busy。"]
                },
                {
                    name: "USART1_DMA_Send()",
                    file: "HardWare/USART/USART.c",
                    signature: "uint8_t USART1_DMA_Send(const uint8_t *data, uint16_t length)",
                    analogy: "它和 USART0 DMA 使用同一套运输逻辑，但 RS485 多了一扇方向门：开门前总线处于接收，发送前必须把 PA1 拉高，完整发完后才允许切回接收。",
                    source: [
                        "uint8_t USART1_DMA_Send(const uint8_t *data, uint16_t length)",
                        "{",
                        "    if ((data == 0) || (length == 0U))",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    if (USART1_DMA_IsBusy() != 0U)",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    dma_channel_disable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);",
                        "    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_DISABLE);",
                        "    usart1_dma_clear_flags();",
                        "    dma_memory_address_config(USART1_TX_DMA,",
                        "                              USART1_TX_DMA_CHANNEL,",
                        "                              DMA_MEMORY_0,",
                        "                              (uint32_t)data);",
                        "    dma_transfer_number_config(USART1_TX_DMA,",
                        "                               USART1_TX_DMA_CHANNEL,",
                        "                               length);",
                        "",
                        "    usart_flag_clear(USART1, USART_FLAG_TC);",
                        "    RS485_DE_SetTransmit();",
                        "    s_usart1_dma_tx_busy = 1U;",
                        "    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_ENABLE);",
                        "    dma_channel_enable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);",
                        "",
                        "    return 1U;",
                        "}"
                    ],
                    flow: [
                        { title: "先复用 USART0 的安全门槛", condition: "data/length 无效，或 USART1_DMA_IsBusy() 仍返回 1。", action: "原样拒绝本次请求，不改变 PA1，不触碰正在发送的 DMA0 CH6。", state: "总线方向和旧传输保持不变。", next: "只有链路空闲且参数有效才准备新帧。" },
                        { title: "清理 DMA0 CH6 的旧事务", condition: "确认 USART1 DMA 空闲。", action: "关闭 DMA0 CH6、关闭 USART1 DMA 请求、清除 FEE/SDE/TAE/HTF/FTF。", state: "传送带停止并回到干净状态。", next: "登记数据地址和长度。" },
                        { title: "装载本帧数据", condition: "DMA0 CH6 已停止。", action: "把 data 写入 memory0_addr，把 length 写入 number；DMA 方向为 memory to peripheral，目标固定为 USART1 DATA。", state: "DMA 知道要从哪里取多少字节。", next: "清除 USART1 TC 并切换 RS485 方向。" },
                        { title: "打开 RS485 发送方向", condition: "DMA 参数已经装载，尚未发出本帧数据。", action: "先清 USART1 TC，再调用 RS485_DE_SetTransmit() 把 PA1 拉高，让收发器连接到发送驱动器。", state: "PA1 高、RS485 进入发送状态；此时才允许 DMA 产生数据波形。", next: "设置 busy 并闭合 DMA 请求链路。" },
                        { title: "启动 DMA0 CH6", condition: "PA1 已经为发送电平。", action: "设置 busy，打开 USART1 TX DMA 请求，再使能 DMA0 CH6。", state: "数据沿 `内存 → DMA0 CH6 → USART1 DATA → PA2 TX → RS485 总线` 流动。", next: "返回启动成功，完成判断交给 USART1_DMA_IsBusy()。" },
                        { title: "返回与 USART0 相同的语义", condition: "DMA 通道启动成功。", action: "return 1U 只表示 DMA 启动；PA1 不能因为函数返回就马上拉低。", state: "PA1 必须保持发送，直到 DMA FTF 和 USART1 TC 都完成。", next: "由忙状态函数执行最终收尾。" }
                    ],
                    branches: [
                        { symptom: "参数无效或 USART1 DMA 忙", result: "返回 0U，PA1 不改变，旧 RS485 帧继续发送。" },
                        { symptom: "启动成功", result: "返回 1U，PA1 保持高电平，等待 DMA 和 USART1 TC。" },
                        { symptom: "DMA/USART1 完成", result: "由 USART1_DMA_IsBusy() 调用 usart1_dma_tx_finish() 拉低 PA1 并清 busy。" }
                    ],
                    verification: ["发送前测量 PA1，应从接收电平切换到发送电平。", "观察 PA2 和 RS485 A/B 线，确认 PA1 高电平覆盖完整数据帧。", "确认 DMA FTF 出现后 PA1 仍保持发送，直到 USART1 TC 置位。", "发送完成后确认 PA1 回到接收电平，下一帧可以被接收。"]
                },
                {
                    name: "USART1_DMA_IsBusy()",
                    file: "HardWare/USART/USART.c",
                    signature: "uint8_t USART1_DMA_IsBusy(void)",
                    analogy: "它是 RS485 总线的放行员：只有确认 DMA 搬完、USART 最后一位发完，才把 PA1 从发送扳回接收；否则下一台设备可能还没等到总线释放。",
                    source: [
                        "uint8_t USART1_DMA_IsBusy(void)",
                        "{",
                        "    if (s_usart1_dma_tx_busy == 0U)",
                        "    {",
                        "        return 0U;",
                        "    }",
                        "",
                        "    if ((dma_flag_get(USART1_TX_DMA,",
                        "                      USART1_TX_DMA_CHANNEL,",
                        "                      DMA_FLAG_FEE) != RESET) ||",
                        "        (dma_flag_get(USART1_TX_DMA,",
                        "                      USART1_TX_DMA_CHANNEL,",
                        "                      DMA_FLAG_SDE) != RESET) ||",
                        "        (dma_flag_get(USART1_TX_DMA,",
                        "                      USART1_TX_DMA_CHANNEL,",
                        "                      DMA_FLAG_TAE) != RESET))",
                        "    {",
                        "        usart1_dma_tx_finish();",
                        "        return 0U;",
                        "    }",
                        "",
                        "    if (dma_flag_get(USART1_TX_DMA,",
                        "                     USART1_TX_DMA_CHANNEL,",
                        "                     DMA_FLAG_FTF) == RESET)",
                        "    {",
                        "        return 1U;",
                        "    }",
                        "",
                        "    if (usart_flag_get(USART1, USART_FLAG_TC) == RESET)",
                        "    {",
                        "        return 1U;",
                        "    }",
                        "",
                        "    usart1_dma_tx_finish();",
                        "    return 0U;",
                        "}"
                    ],
                    flow: [
                        { title: "busy 为 0：总线已经空闲", condition: "s_usart1_dma_tx_busy == 0U。", action: "直接返回 0U，不修改 PA1。", state: "RS485 方向已经由上一次收尾逻辑决定，当前函数不重复拉电平。", next: "busy 为 1 才继续判断硬件。" },
                        { title: "检查 DMA0 CH6 错误", condition: "FEE、SDE 或 TAE 任意一个置位。", action: "调用 usart1_dma_tx_finish()，关闭 DMA 请求和通道，清除标志，调用 RS485_DE_SetReceive() 拉低 PA1，最后清 busy。", state: "即使异常，也不能让 RS485 永远占用发送方向。", next: "异常路径返回 0U。" },
                        { title: "等待 DMA FTF", condition: "没有错误，但 FTF == RESET。", action: "返回 1U，说明内存中仍有数据没有交给 USART1。", state: "PA1 继续保持发送，数据缓冲区不可复用。", next: "FTF 置位后检查 USART1 TC。" },
                        { title: "等待 USART1 TC", condition: "FTF 已置位，但 TC == RESET。", action: "返回 1U，说明 DMA 已经交完最后一个字节，但 USART1 仍可能在发送停止位。", state: "PA1 仍然为发送，避免切换方向截断帧尾。", next: "TC 置位后才允许释放 RS485。" },
                        { title: "完成收尾并释放总线", condition: "FTF 和 TC 都置位。", action: "usart1_dma_tx_finish() 关闭请求、关闭 DMA、清标志、拉低 PA1、清 busy。", state: "RS485 收发器回到接收，其他设备可以重新竞争总线。", next: "返回 0U。" }
                    ],
                    branches: [
                        { symptom: "busy == 0", result: "返回 0U；总线当前空闲。" },
                        { symptom: "DMA 错误", result: "释放 PA1 后返回 0U；异常帧不再继续占用总线。" },
                        { symptom: "DMA 未完成或 USART TC 未完成", result: "返回 1U；PA1 保持发送。" },
                        { symptom: "DMA 和 USART 都完成", result: "PA1 拉低、busy 清零，返回 0U。" }
                    ],
                    verification: ["用逻辑分析仪同时抓 PA1、PA2 和总线，验证 PA1 的高电平覆盖完整帧。", "分别标记 DMA FTF 和 USART TC 出现时刻，确认二者不是同一个事件。", "确认异常路径也会拉低 PA1，避免 RS485 总线被永久占用。"]
                }
            ]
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

    function addTeachingContract(parent, item) {
        var contract = createElement("div", "grid grid-2");
        var entries = [
            ["进入前先确认", item.params],
            ["源码执行主线", "按照下面的步骤从上到下执行：" + item.steps.join(" → ")],
            ["完成后观察", item.result],
            ["下一层交接", item.calls]
        ];

        entries.forEach(function (entry) {
            var card = createElement("article", "info-card");
            card.appendChild(createElement("h3", "", entry[0]));
            card.appendChild(createElement("p", "", entry[1]));
            contract.appendChild(card);
        });
        parent.appendChild(contract);
    }

    function addDetailedInitialization(parent, initialization) {
        var title = createElement("h3", "section-subtitle", "硬件初始化：先把硬件接通，再让代码运行");
        parent.appendChild(title);

        var analogy = createElement("div", "analogy-card");
        analogy.appendChild(createElement("strong", "", "先用一句话建立画面"));
        analogy.appendChild(createElement("p", "", initialization.analogy));
        parent.appendChild(analogy);

        var resourceCard = createElement("div", "info-card");
        resourceCard.appendChild(createElement("h3", "", "本节硬件资源清单"));
        var resourceMap = createElement("div", "source-map");
        initialization.resources.forEach(function (resource) {
            resourceMap.appendChild(createElement("span", "", resource));
        });
        resourceCard.appendChild(resourceMap);
        parent.appendChild(resourceCard);

        var flow = createElement("div", "flow");
        initialization.steps.forEach(function (step, index) {
            flow.appendChild(createElement("div", "flow-box", step));
            if (index < initialization.steps.length - 1) {
                flow.appendChild(createElement("div", "flow-arrow", "→"));
            }
        });
        parent.appendChild(flow);

        parent.appendChild(createElement("h4", "", "把初始化流程逐步讲清楚"));
        var initializationTrace = createElement("div", "trace");
        initialization.steps.forEach(function (step, index) {
            var traceItem = createElement("div", "trace-item");
            var detail = createElement("div", "");
            detail.appendChild(createElement("h3", "", "第 " + (index + 1) + " 步：" + step));

            var purpose = index === 0
                ? "讲授重点：先确认前置资源或时钟已经准备好，后面的寄存器配置才有落点。"
                : index === initialization.steps.length - 1
                    ? "讲授重点：最后不要只看函数返回，要用引脚电平、状态标志或实际外设现象完成验收。"
                    : "讲授重点：把这一动作和原理图、复用号、结构体字段或上一步产生的状态对应起来。";
            detail.appendChild(createElement("p", "", purpose));
            traceItem.appendChild(detail);
            initializationTrace.appendChild(traceItem);
        });
        parent.appendChild(initializationTrace);

        var structureTitle = createElement("h4", "", "初始化结构体/配置项怎么读");
        parent.appendChild(structureTitle);
        var tableWrap = createElement("div", "table-wrap");
        var table = document.createElement("table");
        var thead = document.createElement("thead");
        var headerRow = document.createElement("tr");
        ["字段或对象", "本工程设置", "形象化含义"].forEach(function (heading) {
            headerRow.appendChild(createElement("th", "", heading));
        });
        thead.appendChild(headerRow);
        table.appendChild(thead);
        var tbody = document.createElement("tbody");
        initialization.structure.forEach(function (item) {
            var row = document.createElement("tr");
            row.appendChild(createElement("td", "", item.name));
            row.appendChild(createElement("td", "", item.setting));
            row.appendChild(createElement("td", "", item.meaning));
            tbody.appendChild(row);
        });
        table.appendChild(tbody);
        tableWrap.appendChild(table);
        parent.appendChild(tableWrap);

        var acceptance = createElement("div", "exercise-board");
        acceptance.appendChild(createElement("h3", "", "初始化完成后看什么现象"));
        addList(acceptance, initialization.acceptance, true);
        parent.appendChild(acceptance);
    }

    function addFunctionDetails(parent, functions) {
        parent.appendChild(createElement("h3", "section-subtitle", "函数拆解：像沿着传送带看源码")).setAttribute("data-detail-section", "functions");
        var intro = createElement("p", "section-lead", "讲函数时不要只读函数名。每个函数都按四个问题追踪：从哪里进入、按什么顺序执行、执行后改变了什么、结果交给哪一层。下面的卡片先给出整体闭环，再展开逐步流程。");
        parent.appendChild(intro);

        var grid = createElement("div", "grid grid-2");
        functions.forEach(function (item) {
            var card = createElement("article", "info-card");
            card.appendChild(createElement("h3", "", item.name));

            var analogy = createElement("div", "analogy-card");
            analogy.appendChild(createElement("strong", "", "形象比喻"));
            analogy.appendChild(createElement("p", "", item.analogy));
            card.appendChild(analogy);

            var purpose = createElement("p", "");
            purpose.appendChild(createElement("strong", "", "函数用途："));
            purpose.appendChild(document.createTextNode(item.purpose));
            card.appendChild(purpose);

            var params = createElement("p", "");
            params.appendChild(createElement("strong", "", "输入参数："));
            params.appendChild(document.createTextNode(item.params));
            card.appendChild(params);

            addTeachingContract(card, item);

            card.appendChild(createElement("h4", "", "源码执行轨迹：按代码顺序追踪"));

            var trace = createElement("div", "trace");
            item.steps.forEach(function (step, index) {
                var traceItem = createElement("div", "trace-item");
                var detail = createElement("div", "");
                detail.appendChild(createElement("h3", "", "第 " + (index + 1) + " 步"));
                detail.appendChild(createElement("p", "", step));
                traceItem.appendChild(detail);
                trace.appendChild(traceItem);
            });
            card.appendChild(trace);

            var result = createElement("div", "cause-chain");
            [
                ["输出/副作用", item.result],
                ["调用关系", item.calls],
                ["常见错误", item.errors]
            ].forEach(function (entry) {
                var line = document.createElement("div");
                line.appendChild(createElement("strong", "", entry[0] + "："));
                line.appendChild(document.createTextNode(entry[1]));
                result.appendChild(line);
            });
            card.appendChild(result);
            grid.appendChild(card);
        });
        parent.appendChild(grid);
    }

    function addSourceFlowDetails(parent, guide) {
        parent.appendChild(createElement("h3", "section-subtitle", guide.title));
        parent.appendChild(createElement("p", "section-lead", guide.lead));

        var hardwareFlow = createElement("div", "flow");
        guide.hardwareFlow.forEach(function (item, index) {
            hardwareFlow.appendChild(createElement("div", "flow-box", item));
            if (index < guide.hardwareFlow.length - 1) {
                hardwareFlow.appendChild(createElement("div", "flow-arrow", "→"));
            }
        });
        parent.appendChild(hardwareFlow);

        guide.functions.forEach(function (item, functionIndex) {
            var functionCard = createElement("article", "section-card");
            functionCard.appendChild(createElement("h3", "", "第 " + (functionIndex + 1) + " 段：" + item.name));

            var sourceMap = createElement("div", "source-map");
            sourceMap.appendChild(createElement("span", "", item.file));
            sourceMap.appendChild(createElement("span", "", item.signature));
            functionCard.appendChild(sourceMap);

            var analogy = createElement("div", "analogy-card");
            analogy.appendChild(createElement("strong", "", "先建立这段代码的画面"));
            analogy.appendChild(createElement("p", "", item.analogy));
            functionCard.appendChild(analogy);

            addCode(functionCard, item.file + " · 当前工程真实源码", item.source);

            functionCard.appendChild(createElement("h4", "", "按照源码顺序追踪执行"));
            var trace = createElement("div", "trace");
            item.flow.forEach(function (step) {
                var traceItem = createElement("div", "trace-item");
                var detail = createElement("div", "");
                detail.appendChild(createElement("h3", "", step.title));

                var condition = document.createElement("p");
                condition.appendChild(createElement("strong", "", "进入条件："));
                condition.appendChild(document.createTextNode(step.condition));
                detail.appendChild(condition);

                var action = document.createElement("p");
                action.appendChild(createElement("strong", "", "代码动作："));
                action.appendChild(document.createTextNode(step.action));
                detail.appendChild(action);

                var state = document.createElement("p");
                state.appendChild(createElement("strong", "", "状态变化："));
                state.appendChild(document.createTextNode(step.state));
                detail.appendChild(state);

                var next = document.createElement("p");
                next.appendChild(createElement("strong", "", "下一步："));
                next.appendChild(document.createTextNode(step.next));
                detail.appendChild(next);

                traceItem.appendChild(detail);
                trace.appendChild(traceItem);
            });
            functionCard.appendChild(trace);

            functionCard.appendChild(createElement("h4", "", "所有返回路径都从这里解释"));
            var branches = createElement("div", "debug-list");
            item.branches.forEach(function (branch) {
                var branchCard = createElement("div", "debug-item");
                branchCard.appendChild(createElement("strong", "", branch.symptom));
                branchCard.appendChild(createElement("span", "", branch.result));
                branches.appendChild(branchCard);
            });
            functionCard.appendChild(branches);

            var verification = createElement("div", "exercise-board");
            verification.appendChild(createElement("h3", "", "如何验证这段流程"));
            addList(verification, item.verification, true);
            functionCard.appendChild(verification);
            parent.appendChild(functionCard);
        });
    }

    function revealContainingSection(target) {
        var revealOwner = target.closest("[data-reveal]");
        if (revealOwner) {
            revealOwner.classList.add("is-visible");
        }
    }

    function renderGuide() {
        var body = document.body;
        var lectureId = body.getAttribute("data-lecture-id");
        var guide = guides[lectureId];
        var detailedGuide = detailedGuides[lectureId];
        var main = document.querySelector("main");

        var inlineInitializationTarget = document.querySelector("[data-lecture-init-anchor=\"" + lectureId + "\"]");
        if (inlineInitializationTarget && detailedGuide &&
            inlineInitializationTarget.getAttribute("data-lecture-rendered") !== "true") {
            inlineInitializationTarget.setAttribute("data-lecture-rendered", "true");
            revealContainingSection(inlineInitializationTarget);
            addDetailedInitialization(inlineInitializationTarget, detailedGuide.initialization);
        }

        var inlineTarget = document.querySelector("[data-lecture-anchor=\"" + lectureId + "\"]");
        if (inlineTarget && sourceFlowGuides[lectureId]) {
            if (inlineTarget.getAttribute("data-lecture-rendered") === "true") {
                return;
            }

            inlineTarget.setAttribute("data-lecture-rendered", "true");
            revealContainingSection(inlineTarget);
            addSourceFlowDetails(inlineTarget, sourceFlowGuides[lectureId]);
            return;
        }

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

        if (detailedGuide) {
            addDetailedInitialization(card, detailedGuide.initialization);
            if (sourceFlowGuides[lectureId]) {
                addSourceFlowDetails(card, sourceFlowGuides[lectureId]);
            } else {
                addFunctionDetails(card, detailedGuide.functions);
            }
        }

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
