# Epiphany_GD32_CIMC 项目改名记录

## 任务范围

将 `CIMC_GD32_Epiphany/01_Software/V1/APP_V1` 中的 Keil µVision 工程名称改为 `Epiphany_GD32_CIMC`。

本次只修改工程元数据、工程配置文件名和当前工程 RTE 标识；不修改 `Function`、`HardWare`、`HeaderFiles`、`Library`、`Protocol`、`Startup`、`System`、`User` 下的 C/H 源码、函数名、宏名和业务逻辑。

## G1 判定

- 涉及对象：Keil `.uvprojx`、`.uvoptx`、`.uvguix` 配置文件、当前工程 RTE 目录及其头文件。
- H1 未命中：改动范围小于 5 个工程配置对象。
- H2/H3/H4/H5/H6/H7/H8/H9/H10 未命中：不涉及数据库、接口、权限、资金、公共模块、第三方依赖、跨端服务、CI/部署脚本或业务规则。
- 判定：小型项目配置改名，可直接实施。

## 已实施修改

1. `project/CIMC_GD32_LED_driver.uvprojx` 重命名为 `project/Epiphany_GD32_CIMC.uvprojx`。
2. `project/CIMC_GD32_LED_driver.uvoptx` 重命名为 `project/Epiphany_GD32_CIMC.uvoptx`。
3. 两个同名 `.uvguix` 配置文件同步重命名。
4. `.uvprojx` 中的 `TargetName`、`OutputName` 和 RTE `targetInfo` 改为 `Epiphany_GD32_CIMC`。
5. `.uvoptx` 中的 `TargetName` 改为 `Epiphany_GD32_CIMC`。
6. 当前工程 RTE 目录从 `_CIMC_GD32_LED_driver` 重命名为 `_Epiphany_GD32_CIMC`，其生成头文件标识同步更新。

独立的 `RTE/_CIMC_GD32_Template` 模板未修改。已有 `Objects/Listings` 旧构建产物未删除，重新 Clean/Rebuild 后由 Keil 按新 `OutputName` 生成新产物。

## G3 验收证据

- XML 解析检查：`Epiphany_GD32_CIMC.uvprojx` 输出 `Target=Epiphany_GD32_CIMC`、`Output=Epiphany_GD32_CIMC`；`Epiphany_GD32_CIMC.uvoptx` 输出 `Target=Epiphany_GD32_CIMC`；RTE 输出 `Target=Epiphany_GD32_CIMC`。
- 文件检查：新 `.uvprojx`、`.uvoptx`、`.uvguix` 和当前工程 RTE 头文件均存在；旧同名工程配置文件均不存在。
- 引用检查：活动工程配置中搜索 `CIMC_GD32_LED_driver`，结果为 0；源代码目录中搜索旧名和新名，结果均为 0，证明没有把项目名称混入 C/H 代码。
- 构建边界：当前环境 `Get-Command UV4.exe` 结果为 `NOT_FOUND`，未伪造 Keil 编译结果；用户打开新 `.uvprojx` 后应执行一次 Clean/Rebuild。

