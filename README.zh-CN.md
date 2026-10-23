<div align="center">

# 小小电视盒，真正的 Linux 服务器。

**Aquário STV-3000 Plus · Amlogic S905W2 · Debian Trixie**

[English](README.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<a href="https://www.aquario.com.br/smart-tv-box-stv-3000plus-4k-16gb-android-11/p"><img src="https://t06512.vtexassets.com/arquivos/ids/160015/STV-3000-PLUS-02.png?v=638693729415170000" width="360" alt="Aquário STV-3000 Plus TV box and remote control"></a>

<sub>产品照片来自 Aquário，链接至厂商图片。图片及商标权利归其所有者。这不是测试设备的实拍照片。</sub>

</div>

---

## 你的电视盒不一样？从这里开始。

**“我想在自己的电视盒或电视棒上试试。”** 复制[针对其他设备的研究提示词](docs/AI-OTHER-DEVICE.md)，并要求用中文回答。AI 先询问型号和用途，再交叉检查 GitHub 项目、论坛、失败案例与恢复方法，最后帮助你制定分步指南。如果找不到有证据支持的方案，就必须明确说明。

## 从 Android 电视盒到 Debian 服务器

本项目记录一台 Aquário STV-3000 Plus 改造成小型 Debian 服务器的过程：启用 W1 Wi-Fi、从内置 eMMC 直接启动 Linux、实现 CPU 调频，并加入故障恢复机制。

**从这里开始：** [完整过程（英文）](docs/PROCESS.md) · [独立 AI 提示词](docs/AI-PROMPT.md) · [已发布的贡献](README.md#published-contributions)

> 本仓库是技术案例和研究流程，不是 Linux 发行版或通用安装器。不提供现成磁盘镜像、固件、凭据或私人备份，包含部分板级集成源码，但不是完整启动套件。

## 测试设备上的变化

| 项目 | 起点 | 结果 |
| :--- | :--- | :--- |
| 启动 | 普通 U 盘上约 87 秒 | eMMC 上约 14 秒 |
| 存储 | U 盘写入约 1.7 MB/s | eMMC 写入约 62 MB/s，读取约 158 MB/s |
| Wi-Fi | W1 需要外部厂商驱动 | 适配 Linux 6.18；随无线环境变化约 8–19 MB/s |
| CPU | 固定 1512 MHz | 通过外部 S4 时钟提供程序实现调频 |
| 恢复 | 故障后手动排查 | 持久日志、看门狗及已知可用驱动恢复 |

这些是**单台设备**的历史测量，阶段之间更换了存储和配置。它们不是受控基准测试，不代表性能保证，也不是对独立上游补丁的新硬件测试。

## 按步骤了解过程

1. **确认主板。** 核对 Wi-Fi 芯片、存储、设备树和供电调节器。相同 S905W2 不代表主板相同。
2. **准备恢复。** 保留 Android、引导程序及其环境。在写入内部存储前验证备份和可移动介质启动。
3. **先从可移动介质启动 Debian。** 使用对应的 devmfc 版本。
4. **启用 W1。** 将内核兼容性适配与两项源码修复分开，RF 配置保留在本地。
5. **分别验证时钟与存储。** 从保守设置开始，每次只改变一个变量。
6. **验证通过后再迁移至 eMMC。** 分区布局和安装流程取决于具体主板。
7. **记录证据。** 保存版本、哈希、日志、温度及测试时长。参阅[技术过程](docs/PROCESS.md)。

<details>
<summary><strong>为什么没有现成镜像？</strong></summary>

设备镜像可能包含 Wi-Fi 密码、SSH 密钥、系统身份及应用数据。分发 RF 文件也需要相应许可。因此本仓库提供过程说明和可复现修复的链接，而不分发设备克隆。

</details>

<details>
<summary><strong>其他 S905W2 盒子能用吗？</strong></summary>

可作为研究参考。先确认主板版本、GPIO、供电调节器、固件和分区。不要仅凭 SoC 名称复制 eMMC 偏移量、DTB 或超频参数。

</details>

<details>
<summary><strong>1956 MHz 呢？</strong></summary>

仅为实验。一项短测在两分钟内达到 80 °C，之后还发生过原因未明的故障。2004 MHz 导致死机。应从出厂支持的工作点开始，本参考设备不超过 1800 MHz；这也不保证其他主板稳定。

</details>

## 给读者与 AI 的两条路径

阅读[英文过程文档](docs/PROCESS.md)，或复制[独立提示词](docs/AI-PROMPT.md)，要求 AI 用中文回答。提示词要求先识别硬件、准备备份，再分阶段验证，并明确停止条件。

[源码与构建指南](docs/FIXES.md)包含 W1 独立修复、完整 Linux 6.18 补丁、S4 时钟模块和板级 DTS。不提供固件、预编译模块或 eMMC 安装器。cpufreq DTS 包含实验频率，请先阅读限制。

## 贡献与致谢

[CoreELEC PR #4](https://github.com/CoreELEC/w1-aml/pull/4)以草稿提交；另有 [Moxnatiy issue #1](https://github.com/Moxnatiy/tvbox-wifi-fix/issues/1) 和 [devmfc discussion #269](https://github.com/devmfc/debian-on-amlogic/discussions/269)。当前状态以链接页面为准。独立修复仍需硬件验证。

感谢 [devmfc](https://github.com/devmfc/debian-on-amlogic)、[CoreELEC/Amlogic](https://github.com/CoreELEC/w1-aml)、[Moxnatiy](https://github.com/Moxnatiy/tvbox-wifi-fix)、[LibreELEC](https://github.com/LibreELEC/LibreELEC.tv)、Christian Hewitt 和 Martin Blumenstingl。这是独立社区项目，并非 Aquário 官方产品。

原创文档采用 [CC BY 4.0](LICENSE)。外部代码、照片、固件和商标保留各自的许可与权利。

**参与贡献：** 提交 issue，附上型号和主板版本、内核版本、复现步骤及脱敏日志。删除 SSID、MAC 地址、序列号、公网 IP 和令牌。请区分实际观察与推测。
