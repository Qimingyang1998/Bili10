# Bili10

[![Checks](https://github.com/Qimingyang1998/Bili10/actions/workflows/checks.yml/badge.svg)](https://github.com/Qimingyang1998/Bili10/actions/workflows/checks.yml)
[![Release](https://img.shields.io/github/v/release/Qimingyang1998/Bili10)](https://github.com/Qimingyang1998/Bili10/releases/latest)

BB10 原生哔哩哔哩客户端，使用 Cascades、C++ 和 QML。源码在 BlackBerry Passport（1440×1440）上启用独立界面，其他屏幕沿用 Q10 布局。

手机直接访问 B 站接口与视频 CDN，日常使用不需要电脑或外部网关。播放器的本机回环缓冲通道随应用运行。

## 下载与安装

在 [Releases](https://github.com/Qimingyang1998/Bili10/releases/latest) 下载 `Bili10-0.7.0-direct.bar`。该发行包版本为 **0.7.0.11**，不含以下 Passport 源码改动。

该 BAR 是未签名的开发包，需要设备具备安装自制原生应用的条件。仅开启开发模式不等于满足签名要求；`881 no debug token found` 是设备调试令牌/签名条件未满足，并非视频网络错误。

使用你已有的 BAR 部署工具安装。仓库的 `scripts/install-native.ps1` 也可使用，但需自行准备 `tools/BarDeploy.jar`、其依赖及 Java；这些部署二进制不随源码分发。设备密码只在本机交互输入。

```powershell
& .\scripts\install-native.ps1 -PackagePath "C:\Downloads\Bili10-0.7.0-direct.bar"
```

## 功能

- 登录账号的个性化推荐、换一批、加载更多，以及单独的热门入口。
- 视频搜索、BV号/链接打开、真实封面和分P。
- 扫码登录、收藏、关注动态、B站观看历史和本机最近记录。
- 普通视频的360P/480P单段H.264 MP4播放、按需缓冲、进度拖动和原比例显示。
- 视频下载与封面处理在后台运行；播放器停止、换源、跳转和资源释放使用独立线程。
- 快速操作合并为最新请求，切换时释放旧播放器，旧视频状态不会覆盖新视频。

推荐来自 B 站网页接口，账号标识必须与登录会话一致；不会将游客或热门内容显示为个人推荐。排序可能与官方手机App不同。

## Passport 方屏界面

从源码构建后按屏幕像素尺寸自动选择界面。Passport 首页右滑或点左上角图标打开原生频道侧栏。顶部下滑菜单提供搜索、刷新、账号、布局设置和快捷键一览。可在双列大封面和三列紧凑布局间切换，应用会记住选择。

| 场景 | 快捷键与操作 |
| --- | --- |
| 首页 | S 侧栏，空格搜索，回车提交，Esc 收起。输入期间字母交给输入法 |
| 频道 | W 推荐，P 热门，F 收藏，D 关注动态，H 历史，L 本机最近，M 我的 |
| 列表 | R 刷新，N 更多，T 到顶，B 到底，X 取消加载。触摸键盘上下滑动滚动列表 |
| 账号 | 未登录时进入页面获取二维码，R 刷新或检查登录，M 返回 |
| 播放 | 空格播放或暂停，F 或轻点画面切换等比全屏，I 简介。A/D 跳 15 秒并支持长按，Q/P 跳 10 秒 |
| 评论 | C 展开或关闭，点热门或最新切换排序，N 加载下一页，点有回复的评论查看楼中楼，Esc 逐层返回 |
| 弹幕 | B 开关，默认关闭。显示在视频上方两行，暂停、跳转时清屏，切换分集后重新加载 |
| 帮助 | Z 打开快捷键一览，按任意键关闭 |

Passport 默认请求 720P，可选 360P、480P 和 1080P。仅在接口报告对应格式时追加 1440P 或 2160P。界面按服务端实际返回的画质更新，播放仍受片源、账号权限、单段 MP4 和设备解码能力限制。

评论仅供阅读，每个列表最多约 400 条。弹幕读取当前分集的 XML 列表，每秒最多取一条，同屏最多两条，密集时会跳过部分弹幕。两项按需请求，失败不停止播放。

## Q10 实体键盘

| 按键 | 操作 |
| --- | --- |
| A / D | 后退 / 前进15秒；按住每500毫秒继续一步，松手停止 |
| Q / P | 后退 / 前进10秒 |
| 空格 | 播放 / 暂停 |
| F | 切换影院显示 |
| S（首页） | 搜索 |
| M（首页） | 我的 |
| H（首页） | B站观看历史 |
| R（首页） | 刷新当前列表 |
| T（首页） | 回到列表顶部 |

## 构建

Windows环境需要 Docker Desktop（Linux引擎）、PowerShell、Python 3 和 Git。Docker只用于开发构建。

```powershell
docker build -t bili10-host-tests:qt5 -f tools/qt4-qml-parser/Dockerfile .
& .\scripts\build-native.ps1
```

构建使用固定摘要的外部BB10工具链镜像：

```text
ghcr.io/xiazy/blackberry10-toolchain@sha256:60ce49510a37ed92368cca010bbaabf97b12d209b9fab179e8491b266bb2578f
```

成功后生成 `outputs/Bili10-0.7.0-direct.bar`。脚本先检查Qt4语法，再执行ARM编译、链接、BAR打包及资源校验。SDK及相关工具遵循各自许可条件。

## 测试

以下命令适用于PowerShell，需先完成上面的主机检查镜像构建。

```powershell
& .\scripts\test-qml4.ps1
docker run --rm --mount "type=bind,source=$PWD,target=/src,readonly" bili10-host-tests:qt5 sh -c 'cmake -S /src/native/tests -B /tmp/tests && cmake --build /tmp/tests -j2 && ctest --test-dir /tmp/tests --output-on-failure'
node tests/player-controls-test.js
```

或者用检查镜像内的Node运行最后一项：

```powershell
docker run --rm --mount "type=bind,source=$PWD,target=/src,readonly" bili10-host-tests:qt5 node /src/tests/player-controls-test.js
```

测试覆盖账号推荐解析、登录会话隔离、HTTP Range与缓存、A/D长按、播放器生命周期及进度条同步。Qt4检查使用原版4.8.6词法/语法代码，主机Qt5仅提供基础容器；它不会实例化BB10控件。播放器测试中的阻塞后端仅用于测试，不进入BAR。

0.7已在一台Q10上试用并得到可用反馈，尚未进行系统性内存、帧率或多型号兼容性测试。请在Issue中注明应用版本、系统版本、复现步骤及错误文字，不要提交设备密码、Cookie或登录二维码。

## 当前限制

- 仅支持可取得单段H.264 MP4的普通视频；未实现 DASH 合流和直播。Q10 界面暂不显示弹幕和评论。
- 收藏目前读取第一个收藏夹；观看历史只读取，未实现播放心跳上传。
- 列表最多保留400条元数据；本机最近记录50条；分块缓存128MiB、封面缓存20MiB。
- 登录Cookie保存在应用私有目录；退出本机登录会清除本地会话。
- B站接口可能变化或要求平台校验，具体错误会显示在应用中。

## 目录

```text
native/src/                 原生业务、后台播放器、网络与缓存
native/assets/              Q10 界面、证书与图标
native/assets/passport/     Passport 界面和图标，图标由 scripts/icons.c 生成
native/tests/               主机C++与传输测试
scripts/                    构建、校验、安装及开发探测
tests/                      QML播放控制回归
tools/qt4-qml-parser/        Qt4语法检查工具与上游源码
```

本项目为独立第三方客户端，与哔哩哔哩或BlackBerry无隶属关系。原创代码采用MIT许可证；第三方代码和证书许可见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
