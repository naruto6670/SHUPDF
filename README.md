# 书树 · ShuPDF 1.0.4

Windows x64 轻量阅读器，支持 PDF、电子书、漫画和中文 Markdown。打开电子书自动切换双页，打开漫画可按卷浏览。

![书树首页与竖版封面](tests/bookshelf.png)

## 从源码构建

本仓库以完整补丁和新增文件维护书树。构建脚本会拉取 [SumatraPDF 固定版本](https://github.com/sumatrapdfreader/sumatrapdf/tree/938a3f406d4a78fe511a22a01c44710d3bc2795f)，应用 changes.patch，复制头文件和图标，并从随附的上游翻译资源生成简体中文语言包。

安装 Git、Python 3、Visual Studio 2022 C++ 桌面开发工具（v143）与 Windows SDK 10.0.26100.0。在 VS 2022 的 x64 Native Tools Command Prompt 中运行

```bat
git clone https://github.com/naruto6670/SHUPDF.git
cd SHUPDF
build.cmd
```

首次构建需要联网。生成的便携程序位于 `release104\ShuPDF.exe`。只需还原源码时，运行 `python prepare.py`。源码位于 `source`，翻译资源由官方便携版提取。

## 开始阅读

支持将 PDF 和 Markdown 一起拖到窗口。按 Ctrl + O 打开文档，按 Ctrl + F 搜索。打开仓库中的 [一张纸的比例](Reading24.md) 可试读中文排版、表格、代码和公式。

## 按卷找漫画

直接打开包含多个分卷文件夹的漫画包，或把存放各卷图片的父文件夹拖入书树。左侧书签栏显示分组和卷名。点卷名跳到该卷开头，点旁边的箭头展开图片列表。按 F12 显示或隐藏书签栏，搜索框可以查卷名。只有一层图片的压缩包默认不展开侧栏。若漫画自带 ComicInfo.xml 章节书签，优先使用书内目录。

## 自动切换阅读模式

| 打开内容 | 默认布局 | 翻到下一跨 |
|---|---|---|
| 图片文件夹、图片压缩包、漫画包 | 双页，适合页面，从右往左 | 按 ← |
| EPUB、MOBI、FB2、FB2Z、PalmDoc、LIT | 双页，适合页面，遵循书内方向，通常从左往右 | 通常按 → |
| 单张图片、PDF、Markdown | 沿用原有布局 | 沿用原有操作 |

把整个图片文件夹或装有图片的 ZIP、RAR、7Z、TAR 拖进书树即可阅读，无需手动解压。CBZ、CBR、CB7 和 CBT 也可直接打开。横向跨页图默认独占一跨。单独打开 JPG 只看这一张。

读从左往右的漫画时，在“视图 → 页面显示”中取消“漫画模式”。同一菜单还可改为单页或连续显示。启用文档状态记忆后，重开时优先使用这本书上次的设置。双页适合页面时有翻书动画，关闭 Windows 动画效果可直接切页。

## 最近打开

默认以大图展示最近阅读。书架按原比例展示完整封面。空间充足时放大最近的一本，窄窗口自动调整列数。点击预览或文件名重新打开。右上角的列表按钮可切回详细列表，便于查看路径和固定文件。默认 ThumbnailsType = full。使用旧配置升级时，可将 legacy 改为 full 以生成整页预览。

## 报刊阅读

Markdown 网页视图使用朱红书印、双线刊头、宋体正文、楷体引语和三线表。浅色主题用暖纸色，深色主题使用夜刊配色。纸张颜色只影响阅读显示。

## 个人便携版

- 配置和缓存保存在 profile。程序目录不可写时尝试使用用户目录下的 LocalAppData/ShuPDF。保留上游设置文件名 SumatraPDF-settings.txt。
- 默认在本机记录最近打开的文件，启动时不恢复标签。首页可搜索、固定、移除记录或切换缩略图。关闭设置中的文件历史即可恢复私密封面。Markdown 网页视图依赖 WebView2。
- Windows x64 本地构建，未签名。保留原有文件关联，不通过上游自动更新。升级时请保留自己的 profile。

## 来源与署名

本程序基于 SumatraPDF 与 MuPDF 修改，非上游官方版本。上游提交为 938a3f406d4a78fe511a22a01c44710d3bc2795f。书树版本增加了阅读性能优化、中文 Markdown 样式、树形图标和独立启动页。感谢上游作者与贡献者，详见 AUTHORS、COPYING、COPYING.BSD 与 COPYING.MuPDF。本地项目的 source 目录保留修改后的源码。
