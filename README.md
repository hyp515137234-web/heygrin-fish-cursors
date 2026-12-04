# 比奇堡打工鱼 · Heygrin Fish Cursors

Windows 10 / 11 x64 的非官方同人光标套装。17 个系统位置全部覆盖。日常指针保持静止，后台运行与忙碌可选蓝环动画。

**[下载 Windows 安装包 · x64](https://github.com/hyp515137234-web/heygrin-fish-cursors/raw/refs/heads/main/downloads/Heygrin-Fish-Windows-x64.zip)**　·　[SHA-256 校验值](downloads/SHA256SUMS.txt)　·　[安装说明](docs/install.txt)

![17 款光标设计总览](art/approved.png)

![左边为后台运行，右边为忙碌](docs/motion.gif)

## 安装与恢复

若已安装早期预览包，请用原来的安装程序卸载并恢复，再装此版。仅下载过的请重新下载并解压到新目录。

从仓库的 downloads 目录获取安装压缩包，或按下文自行构建。解压后双击 **Heygrin-Fish-Setup.exe**，选择动态版或全静态版。只修改当前用户设置，不需要常驻服务。请保留这个 EXE，重新运行可切换版本或选择“卸载并恢复原方案”。

按 Win + R 打开 `main.cpl`，在“指针”页查看两套方案。想手动逐个设置时，请将包内 Cursors 目录放在固定位置，再选择“浏览”。[安装、恢复和排查说明](docs/install.txt)

安装程序未签名。[Windows 自动测试](https://github.com/hyp515137234-web/heygrin-fish-cursors/actions)检查文件格式与热点、系统加载、安装失败回滚、重装、切换及恢复，并从下载包的 EXE 中取出光标重新测试。测试使用临时注册表位置。Windows 10 和 11 桌面的实际显示、刷新和多屏缩放尚未逐一人工验证。

## 为什么是 17 项

这里统计“鼠标属性 → 指针 → 自定义”中的可替换位置。微软列出 16 个有标准标识符的指针，其中含位置选择和人员选择，另外单列手写笔。两者合计 17 项。自动滚动方向、浏览器样式、游戏和应用自绘光标不一定跟随系统方案。较旧系统可能只使用前 15 项。

| 系统顺序 | 设计编号 | 用途 | 注册表值和文件主名 |
|---:|---:|---|---|
| 1 | 01 | 正常选择 · Normal Select | `Arrow` |
| 2 | 10 | 帮助选择 · Help Select | `Help` |
| 3 | 04 | 后台运行 · Working in Background | `AppStarting` |
| 4 | 12 | 忙碌 · Busy | `Wait` |
| 5 | 14 | 精确选择 · Precision Select | `Crosshair` |
| 6 | 02 | 文本选择 · Text Select | `IBeam` |
| 7 | 15 | 手写 · Handwriting | `NWPen` |
| 8 | 11 | 不可用 · Unavailable | `No` |
| 9 | 05 | 垂直调整 · Vertical Resize | `SizeNS` |
| 10 | 06 | 水平调整 · Horizontal Resize | `SizeWE` |
| 11 | 07 | 沿对角线调整一 · Diagonal Resize 1 | `SizeNWSE` |
| 12 | 08 | 沿对角线调整二 · Diagonal Resize 2 | `SizeNESW` |
| 13 | 09 | 移动 · Move | `SizeAll` |
| 14 | 13 | 候选选择 · Alternate Select | `UpArrow` |
| 15 | 03 | 链接选择 · Link Select | `Hand` |
| 16 | 16 | 位置选择 · Location Select | `Pin` |
| 17 | 17 | 人员选择 · Person Select | `Person` |

17 个 CUR 各含 32、40、48、56、64、72、80、96、128、192、256 像素。大尺寸由审核图缩放。AppStarting 和 Wait 另有 ANI，每款 16 帧，每帧含 32、48、64 像素三种尺寸，周期约 1.07 秒。两个方案共用 15 个文件。每种尺寸的点击坐标见 [roles.json](docs/roles.json)。

## 安装器行为

- 将内嵌资源写入 `%LOCALAPPDATA%\Heygrin-Fish-1.0`，核对内容，并用 Windows 的 LoadCursorFromFileW 检查所选文件能否加载。
- 在当前用户的 `Control Panel\Cursors` 写入指针和方案名，在其 Schemes 子键注册 Motion 与 Static，调用 SPI_SETCURSORS 请求刷新。
- 首次修改前，将受影响的值、类型及缺失状态保存至 `HKCU\Software\Heygrin\FishCursorsV1\Original`。切换版本时保留首次备份。写入出错时尝试回滚。
- 恢复会覆盖安装后手动修改的相同项。备份只保存原文件路径，原光标文件应保留。卸载只移除内容仍与内嵌资源一致的文件。若系统未刷新，可在鼠标属性中应用方案或注销后再登录。
- 用户路径含逗号、百分号或过长时，安装器会停止，可改用手动安装。程序没有网络通信、自动启动或后台进程。

## 构建

使用 Node.js 24、Python 3.12、Zig 0.13.0。在项目根目录执行下列命令。依赖版本见锁文件和 requirements.txt。

```sh
npm ci
python -m pip install -r requirements.txt
npm run assets
python tools/build.py --tests
python tools/verify.py
python tools/pack.py
```

在 Windows 上另行运行 `build\integration.exe`。测试使用临时注册表子键和临时目录，覆盖系统加载、模拟写入失败、重装、方案切换及还原。测试构建不会刷新桌面指针。实际桌面仍需手动检查箭头尖端、文字选择、缩放、动画、跨显示器显示和卸载恢复。构建输出在 dist 目录。

修改形象时可替换 art/approved.png，并同步调整 bounds2.json 的切片边界和内部背景采样点、eyes.json 的眼部保护范围，以及 roles.json 的角色和热点坐标。蓝环光效的中心及范围在 tools/cursors.cjs 内。安装器源代码在 src/main.c，中文界面在 app.rc。用户参考照片未打包。

## 核对资料

- [微软支持 · 修改鼠标设置及指针方案](https://support.microsoft.com/en-us/windows/hardware/input-devices/change-mouse-settings)
- [Microsoft Learn · About Cursors，含 IDC_PIN、IDC_PERSON 和笔形指针 32631](https://learn.microsoft.com/en-us/windows/win32/menurc/about-cursors)
- [Microsoft Learn · SystemParametersInfoW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow)
- [Studio Cursor · Windows 11 方案顺序及注册表名称对照](https://studiocursor.com/guides/install-custom-cursor-windows-11/)

## 许可

[MIT](LICENSE) 适用于程序和技术文档。角色图像与商标另见 [作品说明](NOTICE.md)。本项目没有官方关联。
