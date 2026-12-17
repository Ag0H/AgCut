# AgCut · 第一版与 C++ 读码笔记

双击 AgCut.exe，打开「测试 4比3.mp4」或拖入本地视频。空格播放/暂停，拖动进度条定位，左右方向键每次请求移动 100 毫秒（不是逐帧）。I 标入点，O 标出点，重置恢复整段。选 16:9 1920×1080 即横向铺满；观察测试图案在切换时的变化。导出在源目录新建 _AgCut_编号.mp4，不覆盖同名文件。预览播放整条素材，选区影响导出，不会自动在出点停下。

Windows 预览依赖系统解码器。导出需要 PATH 中的 ffmpeg.exe；H.264 CRF 18 fast，取第一路视频和可选的第一路音频，音频转 AAC，不保留其他轨道。不是无损剪切。原比例模式不做缩放，奇数宽高素材可能不适合 yuv420p。导出期间不能关窗口或调整选区。修改源码后关闭程序，双击 build.bat 用本机 MinGW 重新编译。

## 从 I 键跟到成片

先看 test.cpp，把 `Edit e{4000}` 当成一个 4 秒的视频选区。试着猜每个 assert 的真假，再打开 edit.hpp。比从 Windows 入口函数开始读省事得多。

### 时间存在哪儿？

`using Ms = long long` 只是给整数起别名，提醒我们用毫秒，不会自动检查单位。`Edit` 的构造函数把 last 和 total 都初始化为视频总长。first、last、total 是私有成员，外面不能直接改。`markIn(Ms t)` 的 t 按值传递，返回后参数消失，但赋值给 first 的那份数据属于对象。在 main.cpp 里 edit 定义在函数外，有静态存储期，按键处理结束它也还在。重新打开视频时用 `edit=Edit(length)` 覆盖旧状态。

`duration() const` 中的 const 是对调用者的承诺：查询时不修改对象的普通成员。时长每次用 last-first 算，不另外保存一份，避免改了入点却忘记更新时长。试一试：先把出点定在 3000，再标入点 3000。`>=` 会提前返回 false，旧数据不变。test.cpp 专门检查了这件事。

### 为什么不用两个程序分别处理鼠标和键盘？

在 main.cpp 搜 `action(LOWORD(w))`，这是按钮入口；再搜 `VK_SPACE`，这是键盘入口。两条路都会进入 action。I 对应 case 3，调用 edit.markIn(pos)，selection() 再从对象读取时间更新界面。按钮上的文字不是数据源。

### 预览和导出怎样对上？

`Preset` 用 struct 把名字、宽、高放一起。layout() 用 `double(p.w)/p.h` 算显示比例，先转 double 是为了避免整数相除截断。导出时 exportClip() 读取同一个预设，stretch() 生成 scale 和 setsar。一个改窗口，一个改像素。预览不会让你看见压缩损失。

### 这次真实遇到的 bug

创建播放器返回成功，立即查询时长和画面尺寸却都返回 0xc00d36b2（MF_E_INVALIDREQUEST）。创建成功与素材就绪是两个状态。现在 openClip() 发起加载，窗口每 50 毫秒收到 WM_TIMER，tick() 调用 ready() 检查，最多等 8 秒。不要在窗口线程里 Sleep(8000)，否则它连重绘和鼠标消息都处理不了。

导出同理。CreateProcessW 启动独立的 FFmpeg 进程，WaitForSingleObject(job,0) 中的 0 表示立即返回。进程结束后检查退出码、CloseHandle 释放句柄。这里没有自己写多线程编码器。Windows 的 HANDLE 是系统资源标识，和普通整数不同，丢掉变量不等于归还资源。

## 测试

MinGW 终端执行 `g++ -std=c++20 -static test.cpp -o check.exe` 再执行 `./check.exe`。窗口测试用 `python smoke.py`，需要 Windows、Python、FFmpeg、FFprobe 和同目录测试片。先关闭同名测试窗口；测试会播放一小段提示音，用临时副本导出并检查宽高比、时长和音轨，结束后清理临时目录。窗口测试检查控件大小而非显示器上的像素。