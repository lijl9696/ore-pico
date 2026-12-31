# Ore

**Less noise, Pure Ore.**

Ore 是小纸 Pico 墨水屏阅读器的独立固件：ESP32-S3 · 684×1216 · 16 灰阶 · 8 MiB PSRAM。专注安静、克制、离线可用的阅读体验。当前版本 **0.1.0**。

## 特性

### 阅读

- EPUB 电子书：目录跳转、书签、脚注、词典查词、图片与 SVG、章节分页与预加载；
- CBZ 漫画：渐进解码、回翻缓存、画质/流畅档位；
- 五种正文翻页模式（直接 / 高清 / 水波纹 / 极速 / 扫描）与残影治理；
- 阅读统计：单书进度、累计时长、每日阅读记录。

### 书库

- 分类 / 全部 / 最近 / 收藏 四个标签，默认分类视图；子目录即分类，自动记住上次选择；
- 拼音首字母前缀搜索（如 `st` → 三体）；
- 封面、书名、作者、阅读进度一屏管理。

### 锁屏书签（0.1.0 新版式）

- 竖屏四段：01 农历（公历日 + 农历/干支/节日节气/宜）→ 02 月度阅读热力图 → 03 最近阅读 → 04 阅读进度；
- 横屏双页布局；默认壁纸与启动画面使用 Ore 字标。

### 个性化

- 壁纸、锁屏遮罩、阅读背景、首页横幅、字体、自定义左上角状态栏文案（默认 `Less noise, Pure Ore.`）。

### 传输与系统

- Wi-Fi 网页传书（浏览器拖入 EPUB / CBZ / 字体 / 壁纸等）与 USB 连接，带队列与 SHA-256 校验；
- 固件升级、网页安装器与离线安装包；
- TF 卡目录 `Ore/`：`books` `fonts` `covers` `banners` `wallpapers` `masks` `backgrounds` `dicts` `.ore/`（内部缓存）。

### 桌面模拟器

- 与设备共用源码的 macOS SDL2 模拟器（`simulator/`），用于界面预览与回归测试。

## 硬件

RDP-G01-W / E0470A01，ESP32-S3，684×1216 墨水屏，16 灰阶，8 MiB PSRAM，16 MiB Flash，TF 卡；固件平台 ESP-IDF **v6.1**。

## 构建

- 设备固件：`idf.py build`（详见 [docs/BUILDING.md](docs/BUILDING.md)）；
- PC 模拟器（macOS / SDL2）：`cmake -S simulator -B build-sim-mac -G Ninja -DPN_SIM_SDL=ON`，再 `cmake --build build-sim-mac`。

## 目录结构

```
main/        应用入口与设备状态机
components/  核心与功能模块（pn_core / pn_reader / pn_library / pn_personalization …）
simulator/   Mac SDL2 模拟器与回归测试
assets/      启动图、传书网页、字库等资源
tools/       构建、美术生成与打包脚本
docs/        架构、构建、安装、UI 等文档
tests/       测试与素材
LICENSES/    第三方组件许可与来源清单
```

## 许可与版权

Ore 是基于开源项目 [PicoNano / NanoBook-152](https://github.com/windssea/pico_nano) v1.5.2（commit `615817a654680ffa0b9372751e19a3f9ff540056`）修改而来的版本，主要修改内容即本 README 上半部分描述的特性与 0.1.0 改动。

- 许可证：**Apache License 2.0**（见 [LICENSE](LICENSE)），修改部分同样按 Apache-2.0 提供；
- 原版权归 `pico_nano contributors` 所有，源文件 SPDX 版权与许可声明全部保留；
- Apache-2.0 允许商业使用、修改与再分发，需保留版权与许可声明、说明已修改，且不得用原项目名称暗示背书；
- 第三方组件许可（BSD-3-Clause / MIT / OFL / LGPL 等）保持不变，见 [LICENSES/](LICENSES) 与各组件内声明；
- 本仓库不包含上游 `releases/` 目录中的历史固件发布包。

## 鸣谢

以下鸣谢与来源声明沿用自上游 PicoNano README，各项目版权与许可保持不变。

感谢小纸阅读器与开源社区的作者和维护者。以下汇总现行文档、历史归档及来源清单中记录的参考项目；实际复用代码、资源与设计参考分别注明。

### 硬件来源与阅读器参考

| 项目 | 本项目中的来源或参考内容 |
| --- | --- |
| [MindReset/read_pico_firmware](https://github.com/MindReset/read_pico_firmware) | 小纸阅读器官方固件；板级支持、PMU、触控、传感器和屏幕波形等复用来源，固定提交及逐文件摘要见[来源清单](LICENSES/reference-manifest.json)。 |
| [wegooo-cell/read-pico-reader](https://github.com/wegooo-cell/read-pico-reader) | 阅读交互、翻页刷新、预排与预绘制、传书及系统调度的源码分析参考。 |
| [yiifanrecyclable/PicoReader-ifEdition](https://github.com/yiifanrecyclable/PicoReader-ifEdition) | 全页刷新、局部输入反馈及周期维护策略参考。 |
| [chinoryunqin/RickyOS](https://github.com/chinoryunqin/RickyOS) | 字体缓存、内存预算和章节持久模型的源码分析参考。 |
| [CloudZao/Metalio-E-INK4](https://github.com/CloudZao/Metalio-E-INK4) | 字形与页面预热、后台解析及输入反馈的设计参考。 |
| [446599/whiteos](https://github.com/446599/whiteos) | 产品展示与交互设计参考。 |

参考内容的固定提交、采纳范围和取舍见[阅读响应记录](docs/archive/2026-10-14/READING_RESPONSE_PLAN.md)及[来源与决策](docs/archive/2026-10-14/SOURCES_AND_DECISIONS.md)。设计参考不表示整套固件移植或代码复用，也不表示相关项目对PicoNano的背书。

### 开源组件、协议与资源

| 项目 | 用途与来源 |
| --- | --- |
| [ESP-IDF](https://github.com/espressif/esp-idf) | ESP32-S3固件平台，以及随SDK提供的[FreeRTOS](https://www.freertos.org/)、[FatFs](https://elm-chan.org/fsw/ff/)、[lwIP](https://savannah.nongnu.org/projects/lwip/)和[Mbed TLS](https://github.com/Mbed-TLS/mbedtls)等组件。 |
| [epdiy](https://github.com/vroland/epdiy) | 并行墨水屏驱动；当前裁剪fork经官方参考固件引入，差异及LGPL声明见[组件说明](components/epdiy/README.md)。 |
| [FreeType](https://freetype.org/) | 字体解析与光栅化，采用FTL；[固定来源](LICENSES/freetype-manifest.json)。 |
| [LittleFS](https://github.com/littlefs-project/littlefs) / [esp_littlefs](https://github.com/joltwallet/esp_littlefs) | 内部存储文件系统与ESP-IDF适配；[固定来源](LICENSES/littlefs-manifest.json)。 |
| [zlib](https://zlib.net/) / [Expat](https://github.com/libexpat/libexpat) | 压缩资源解码与XML解析；[zlib清单](LICENSES/zlib-manifest.json)、[Expat清单](LICENSES/expat-manifest.json)。 |
| [libspng](https://github.com/randy408/libspng) / [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo) | PNG/JPEG图像解码；[PNG来源](LICENSES/spng-manifest.json)、[JPEG来源](LICENSES/jpeg-manifest.json)。 |
| [cJSON](https://github.com/DaveGamble/cJSON) / [Nayuki QR-Code-generator](https://github.com/nayuki/QR-Code-generator) | JSON解析与二维码生成；[JSON来源](LICENSES/cjson-manifest.json)、[QR来源](LICENSES/qr-manifest.json)。 |
| [TinyUSB](https://github.com/hathach/tinyusb) / [esp_tinyusb](https://components.espressif.com/components/espressif/esp_tinyusb) | USB设备栈与ESP-IDF适配；[组件与许可清单](LICENSES/usb-manifest.json)。 |
| [esptool](https://github.com/espressif/esptool) / [esptool-js](https://github.com/espressif/esptool-js) / [pako](https://github.com/nodeca/pako) | USB安装工具、网页串口安装及其随包解压依赖；[网页工具来源](LICENSES/esptool-js-manifest.json)。 |
| [ZXing载荷说明](https://github.com/zxing/zxing/wiki/Barcode-Contents) | Wi-Fi二维码内容格式参考。 |
| [lunar-javascript](https://github.com/6tail/lunar-javascript) | 离线中式黄历数据的生成来源；[固定提交与MIT许可](LICENSES/calendar-manifest.json)。 |
| [Noto Sans SC / Google Fonts](https://github.com/google/fonts/tree/main/ofl/notosanssc) | 内置中文与应急字库的OFL源字体；[UI字库清单](LICENSES/ui-font-manifest.json)、[正文字库清单](LICENSES/reading-font-manifest.json)。 |
| [HarmonyOS Sans / 华为](https://developer.huawei.com/consumer/cn/design/resource) | 原始字体资源；使用范围、摘要及原许可见[字体来源清单](LICENSES/harmony-font-manifest.json)。 |
| [ECDICT](https://github.com/skywind3000/ECDICT) / [chinese-xinhua](https://github.com/pwxcoo/chinese-xinhua) / [CC-CEDICT](https://www.mdbg.net/chinese/dictionary?page=cc-cedict) | 网页刷机页可选开源 StarDict 离线词典数据（MIT / MIT / CC BY-SA 4.0）；原许可分别见 [ECDICT](LICENSES/ECDICT-LICENSE.txt)、[chinese-xinhua](LICENSES/chinese-xinhua-LICENSE.txt)、[CC-CEDICT](LICENSES/CC-CEDICT-LICENSE.txt)。 |
| [SDL2](https://github.com/libsdl-org/SDL/tree/SDL2) / [fontTools](https://github.com/fonttools/fonttools) | PC模拟器显示与字体资源生成工具。 |

### 资料、工具与历史选型参考

- [ESP工具链资料](https://github.com/espressif/esp-toolchain-docs)、[QEMU](https://www.qemu.org/)、[esp-emulator](https://github.com/espressif/esp-emulator)、[Wokwi](https://docs.wokwi.com/getting-started/supported-hardware)：芯片仿真与开发环境评估资料。
- [MuPDF](https://mupdf.com/releases)、[LVGL](https://lvgl.io/)：历史引擎或UI框架选型参考；当前固件未集成。 [calibre](https://manual.calibre-ebook.com/en/conversion.html#pdf-conversion)：外部书籍转换资料，不捆绑进入固件。
- [stb](https://github.com/nothings/stb)：历史图像工具及来源保留约束中提及的项目；当前PNG/JPEG解码采用上述libspng与libjpeg-turbo。
- [W3C EPUB](https://www.w3.org/TR/epub-33/)与[CSS](https://www.w3.org/TR/css-cascade/)、[NIST SHA-256规范](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.180-4.pdf)、[GNU Binutils链接器资料](https://sourceware.org/binutils/docs/ld/Options.html)：格式、摘要和链接机制的规范依据。
- [CMake](https://cmake.org/)、[Ninja](https://ninja-build.org/)、[Python](https://www.python.org/)、[Node.js](https://nodejs.org/)、[Docker](https://www.docker.com/)：构建、资源生成和回归环境工具。

各项目版权、原许可证和固定来源保持不变，以上鸣谢不替代[LICENSES](LICENSES)及组件内的许可声明。
