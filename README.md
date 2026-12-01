# Bili10

[![Checks](https://github.com/Qimingyang1998/Bili10/actions/workflows/checks.yml/badge.svg)](https://github.com/Qimingyang1998/Bili10/actions/workflows/checks.yml)
[![Release](https://img.shields.io/github/v/release/Qimingyang1998/Bili10)](https://github.com/Qimingyang1998/Bili10/releases/latest)

适配 BlackBerry Q10 的 BB10 原生哔哩哔哩客户端，使用 Cascades、C++ 和 QML。

手机直接访问 B 站接口与视频 CDN，日常使用不需要电脑或外部网关。播放器的本机回环缓冲通道随应用运行。

## 下载与安装

在 [Releases](https://github.com/Qimingyang1998/Bili10/releases/latest) 下载 `Bili10-0.7.0-direct.bar`。当前应用版本为 **0.7.0.11**。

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

## 实体键盘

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

- 仅支持可取得单段H.264 MP4的普通视频；未实现DASH合流、弹幕、评论和直播。
- 收藏目前读取第一个收藏夹；观看历史只读取，未实现播放心跳上传。
- 列表最多保留400条元数据；本机最近记录50条；分块缓存128MiB、封面缓存20MiB。
- 登录Cookie保存在应用私有目录；退出本机登录会清除本地会话。
- B站接口可能变化或要求平台校验，具体错误会显示在应用中。

## 目录

```text
native/src/                 原生业务、后台播放器、网络与缓存
native/assets/              Cascades界面、证书与图标
native/tests/               主机C++与传输测试
scripts/                    构建、校验、安装及开发探测
tests/                      QML播放控制回归
tools/qt4-qml-parser/        Qt4语法检查工具与上游源码
```

本项目为独立第三方客户端，与哔哩哔哩或BlackBerry无隶属关系。原创代码采用MIT许可证；第三方代码和证书许可见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
