# OLED 开漏与 I²C 时序图 HTML 更新归档

## 更新日期

2026-08-21

## 更新范围

- 课程页面：`D:\desktop\2027年CIMC培训\HTML+Markdown\嵌入式开发12：Oled\HTML\index.html`
- 共享讲授指南：`D:\desktop\2027年CIMC培训\HTML+Markdown\00_课程总览\HTML\assets\lecture-guide.js`

## 本次内容

1. 在 I²C 电气部分补充开漏输出的完整解释：主动拉低、释放/高阻、外部上拉、线与关系，以及 ACK 阶段的控制权交接。
2. 增加开漏电气结构 SVG：VDD、上拉电阻、SDA 总线、MCU 下拉管和 OLED 下拉管。
3. 增加完整 I²C 字节时序 SVG：空闲、START、D7～D0、ACK、STOP，并标出 SDA 的采样规律。
4. 增加 ACK 专用时序 SVG：主机发送第 8 位、释放 SDA、上拉恢复、OLED 拉低 ACK、主机重新接管。
5. 增加推挽强拉高、缺少上拉、SDA 在 SCL 高电平期间异常变化等典型故障说明。
6. 在共享讲授指南中同步增加开漏层、时序读图层、课堂演示步骤、排障现象和课堂问题。

## 实现约束

- 图形使用页面内嵌 SVG，无第三方资源和网络依赖。
- SVG 使用 `title`、`desc` 和 `aria-labelledby`，并复用课件现有主题变量，支持明暗主题。
- 本次只更新 HTML 课件、共享讲授指南和归档，不修改 OLED 固件、GPIO 配置或工程编译文件。

## 验收重点

- 能从页面解释“开漏输出高电平不是主动推高，而是释放后由上拉形成”。
- 能在完整时序图中指出 START、8 个数据位、第 9 个 ACK 时钟和 STOP。
- 能在 ACK 图中指出主机与 OLED 的 SDA 控制权交接。
- 页面脚本保持可解析，HTML 使用 UTF-8，SVG 标识符不重复，内部导航与复制代码目标有效。
