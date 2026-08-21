# OLED APP 层与 HTML 同步归档

- 日期：2026-08-21
- 用户要求：用户已完成 OLED 硬件移植，要求补写 APP 端并同步 OLED HTML 课件。
- 参考源码：`D:/desktop/2027年CIMC培训/081501/APP/Driver/OLED/`

## 本次实现

本次没有修改用户已经完成的 `HardWare/OLED` 硬件移植，而是基于其实际导出的 API 完成 APP 封装：

- `Function/APP_OLED.h`
  - `APP_OLED_Init()`
  - `APP_OLED_Clear()`
  - `APP_OLED_ShowLine8()`：4 行 6×8 ASCII 文本
  - `APP_OLED_ShowLine16()`：2 行 8×16 ASCII 文本
  - `APP_OLED_ShowNumber()`：带坐标和边界检查的数字显示
  - `APP_OLED_Refresh()`
- `Function/APP_OLED.c`
  - 负责行号、字符串长度、空格补齐和 APP 到硬件接口的转换。
  - 启动时显示 `GD32 CIMC` 与 `OLED READY`。
  - 不直接操作 PB8/PB9，不接入 ADC、KEY、RS485 业务状态，也没有加入高频 OLED 调度任务。
- `Function/Function.c`
  - 在 `System_Init()` 中调用 `APP_OLED_Init()`。
- `HeaderFiles/HeaderFiles.h`
  - 加入 `APP_OLED.h` 公共声明。

## HTML 同步

已更新：

- `D:/desktop/2027年CIMC培训/HTML+Markdown/嵌入式开发12：Oled/HTML/index.html`
- `D:/desktop/2027年CIMC培训/HTML+Markdown/00_课程总览/HTML/assets/lecture-guide.js`

课件现在明确区分：

1. `HardWare/OLED` 的 I²C、SSD1306、GRAM 和字模职责。
2. `APP_OLED` 的启动画面、按行显示、数字显示和统一刷新职责。
3. 当前没有擅自增加 OLED 任务，业务页面由后续需求决定。

## 验收结果

- APP_OLED + Function.c GCC 严格语法检查：通过。
- 用户 OLED 硬件源 + APP_OLED + Function.c GCC 语法链检查：通过；对 081501 字库的 `missing-braces` 和 CMSIS 参数告警使用检查命令抑制，未修改字库和硬件文件。
- `lecture-guide.js` `node --check`：通过。
- HTML 页面数量：16。
- OLED HTML API 文档覆盖：通过。
- UTF-8 检查：通过。
- HTML 重复 ID：0。
- HTML 内部锚点错误：0。
- HTML 代码复制目标错误：0。
- 旧的 `APP_OLED_Task`、`OLED_StatusTask`、`Key_Value`、`adc_value` 示例残留：0。

ARMCC/Keil 全量构建未执行：当前环境找不到 `unify_builder.exe`、`armcc` 或 `UV4`。因此仍需在用户本地 ARMCC 工具链下完成最终编译、烧录和 OLED 实物显示验收。
