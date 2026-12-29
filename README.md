# 人脸门禁与访客管理系统（Qt Widgets 桌面程序）

> 2026 秋季学期《Qt 应用程序开发》课程设计 · 题库第 28 题
>
> 单门禁点办公楼场景：员工用「工号 + 密码」通行，访客预约并审核通过后用「临时授权码」通行，
> 管理员在 PC 端统一管理；摄像头负责实时预览与抓拍留证，不涉及人脸识别算法；
> 程序内置一个独立的虚拟门锁模块（独立线程 + 本机 TCP 9100 端口），无需任何硬件即可完整演示。

## 功能概览

| 页面 | 功能 |
|---|---|
| 总览看板 | 门禁设备状态灯、今日通行数 / 今日拒绝数 / 访客有效授权数、最近告警列表（支持单条 / 全部确认），每 2 秒自动刷新 |
| 人员管理 | 员工登记（含照片选择）、编辑、停用 / 启用、按工号 / 姓名 / 部门搜索；密码使用 SHA-256 + 随机盐存储 |
| 门禁通行 | 左侧 `QCamera` 实时预览 + 抓拍缩略图；右侧支持「员工通行（工号 + 密码）」与「访客通行（临时授权码）」两种核验；核验通过后跨线程下发 `open_door` 命令并等待 ACK，结果（成功 / 拒绝 / 超时 / 门锁拒绝）实时反馈，抓拍路径与结果写入通行记录 |
| 访客预约 | 访客登记、预约时段、审核通过 / 拒绝；通过时生成 6 位数字临时授权码；超过有效期自动标记「已过期」并立即在门禁核验中失效 |
| 通行记录 | 按时间范围 / 类型（员工 / 访客）/ 结果（放行 / 拒绝）/ 关键字筛选，右侧查看抓拍留证与详情，支持导出 UTF-8（带 BOM）CSV |
| 通信监控 | 实时收发报文列表（时间、方向、类型、seq、ACK 耗时、原始 JSON，非法报文红色标出）、发送 / 接收 / 非法帧 / 重复丢弃计数、心跳状态、通信日志，以及虚拟门锁故障注入面板 |

## 环境与技术栈

- Qt 5.12.11（MinGW 7.3.0 64-bit），qmake 工程
- 模块：`core gui widgets sql network multimedia multimediawidgets`
- 数据库：SQLite（`data/access.db`，程序首次启动自动创建并建表）
- 无第三方库、无外部服务、无硬件依赖

## 目录结构

```
AccessControl/
├─ AccessControl.pro          qmake 工程文件
├─ README.md
├─ tools/
│  └─ package_release.bat     Windows Release 打包脚本（qmake + windeployqt + MinGW 运行库）
├─ resources/
│  ├─ resources.qrc
│  └─ style.qss               全局暗色样式表
├─ src/
│  ├─ main.cpp
│  ├─ ui/                     界面层
│  │  ├─ mainwindow.*         主窗口：侧边导航 + QStackedWidget + 通信线程管理 + 告警写入
│  │  ├─ pages/               6 个业务页面
│  │  ├─ dialogs/             人员编辑、访客登记对话框
│  │  └─ widgets/camerawidget.*  摄像头预览 / 抓拍 / 本地降级组件
│  ├─ core/                   业务层
│  │  ├─ accessservice.*      员工 / 访客核验与通行记录写入
│  │  ├─ recordservice.*      CSV 导出
│  │  └─ model/               QAbstractTableModel：人员 / 访客 / 通行记录
│  ├─ net/                    通信层
│  │  ├─ protocol.*           JSON 行协议编解码与字段校验
│  │  ├─ devicelink.*         QTcpSocket 客户端：心跳看门狗、ACK 超时重试、去重、非法报文拒绝、自动重连
│  │  └─ doorsimulator.*      QTcpServer 虚拟门锁：hello / heartbeat / open_door / door_state 与故障注入
│  └─ data/                   数据层
│     ├─ database.*           SQLite 连接、建表、种子数据
│     ├─ passwordutil.*       SHA-256 + 随机盐
│     └─ dao/                 persondao / visitordao / passrecorddao / alertdao / devicedao
└─ tests/                     控制台自动化测试（qmake 工程，独立编译）
   ├─ commtest/               协议与通信链路集成测试（31 项）
   └─ accesstest/             核验 / 访客过期 / 记录筛选 / CSV 导出测试
```

## 构建与运行

### Qt Creator（推荐）

1. 打开 `AccessControl.pro`，选择 `Desktop Qt 5.12.11 MinGW 64-bit` 套件；
2. 构建并运行即可（首次运行会在可执行文件同级 `data/` 下创建数据库与抓拍目录）。

### 命令行

```bash
qmake AccessControl.pro
mingw32-make -j4
release\AccessControl.exe
```

启动后自动完成：

- 在独立线程启动虚拟门锁 `DoorSimulator`，监听 `127.0.0.1:9100`；
- 在独立线程启动通信客户端 `DeviceLink`，连接本机 9100，断线 1.5 秒自动重连；
- 探测 USB 摄像头：有则 `QCamera` 实时预览；无（或被占用）则自动降级为本地生成的模拟画面，并可通过按钮切换本地图片 / 本地视频。

首次使用请先在「人员管理」新增一名员工（如工号 `E1001`、密码 `1234`），再到「门禁通行」核验。

### 发布打包（Release + 依赖）

```bat
tools\package_release.bat
```

脚本会：Release 方式重新构建 → 复制 `AccessControl.exe` 到 `dist\AccessControl\` → 执行 `windeployqt` 部署 Qt 依赖 → 额外复制 MinGW 运行库（`libgcc_s_seh-1.dll`、`libstdc++-6.dll`、`libwinpthread-1.dll`）→ 附带本 README。打包完成后整个 `dist\AccessControl\` 目录可直接拷贝到未安装 Qt 的机器双击运行。

## 自动化测试

两套测试均为纯控制台 qmake 工程，可直接在源码目录之外做 shadow build：

```bash
# 通信层：协议非法字段拒绝、ACK 超时重试、丢包重试、重复 seq 去重、离线重连、心跳看门狗
qmake tests/commtest/commtest.pro && mingw32-make -j4
release\commtest.exe

# 业务层：员工核验、访客核验与过期、通行记录筛选、CSV 导出
qmake tests/accesstest/accesstest.pro && mingw32-make -j4
release\accesstest.exe
```

`commtest` 输出每项 `PASS/FAIL` 与汇总；`accesstest` 打印各场景判定结果。`accesstest` 在自身运行目录创建临时 `test.db` 与 `out.csv`，不影响主程序数据。

## 通信协议（上位机 ↔ 虚拟门锁，JSON over TCP，`\n` 分帧）

统一信封：

```json
{"device_id":"door-01","msg_type":"open_door","timestamp":1767000000000,"seq":3,"payload":{}}
```

| 字段 | 说明 |
|---|---|
| device_id | 设备编号，默认 `door-01` |
| msg_type | 消息类型，未知类型直接拒绝 |
| timestamp | 毫秒时间戳，非负数值 |
| seq | 帧序号，非负 32 位整数；命令与 ACK 用同一 seq 关联 |
| payload | JSON 对象；ACK 的 payload 为 `{"code":0,"msg":"..."}`，`code=0` 表示成功 |

消息类型：

- 设备 → 上位机：`hello`（连接建立后立即上报设备信息与门状态）、`heartbeat`（每 2 秒）、`door_state`（`open` / `closed`）、`access_result`、`ack`
- 上位机 → 设备：`open_door`、`query_status`、`set_config`

异常与可靠性策略（对应 `DeviceLink` / `DoorSimulator` 实现）：

| 场景 | 处理 |
|---|---|
| 字段缺失 / 类型错误 / 未知 msg_type / 非 JSON | `Protocol::decode` 返回失败原因，整帧丢弃并计入非法帧数，监控页红色显示，同时写入告警表 |
| 命令 2 秒未收到 ACK | 同 seq 重发，最多重试 2 次；仍失败则发出「设备响应超时（已重试 2 次）」 |
| 模拟器收到重复 seq 的命令 | 直接重发缓存的 ACK，不重复执行开门 |
| 上位机收到重复 seq 的设备消息 / 未知 ACK | 丢弃并计数（监控页「重复丢弃」） |
| 心跳 5 秒未收到任何设备消息 | 看门狗判定设备离线，写告警、看板与状态栏变红 |
| 连接断开 | 1.5 秒后自动重连；重连成功写入「设备恢复」告警 |
| 单帧超过 64KB 或缓冲区溢出 | 丢弃未分帧数据，避免内存无限增长 |

## 数据库（SQLite，`data/access.db`）

| 表 | 用途 |
|---|---|
| person | 员工：工号（唯一）、姓名、部门、角色、密码盐 / 哈希、照片路径、状态、登记时间 |
| visitor | 访客：姓名、手机号、被访人、生效 / 失效时间、状态（0 待审核 / 1 已通过 / 2 已拒绝 / 3 已过期）、临时授权码 |
| pass_record | 通行记录：主体类型与 ID、方向、结果（allow / deny）、原因、抓拍路径、设备、时间 |
| device | 设备：名称、地址、端口、在线状态、最近在线时间 |
| alert | 告警：级别（info / warning / error）、类型、内容、时间、是否确认 |

## 六类 Qt 模块使用说明

| 模块 | 用在哪 | 为什么用 |
|---|---|---|
| Qt Widgets | 主窗口、6 个页面、对话框、样式表 | 桌面端管理界面全部由 Widgets 构建 |
| Model/View | `PersonTableModel`、`VisitorTableModel`、`PassRecordTableModel`（继承 `QAbstractTableModel`）驱动 `QTableView` | 数据与展示分离，支持重置刷新、着色与对齐 |
| Qt Network | `DeviceLink`（`QTcpSocket`）+ 内置 `DoorSimulator`（`QTcpServer`） | 结构化 JSON 行协议通信、心跳、ACK 重试与故障注入 |
| Qt SQL | `Database` + 各 DAO（SQLite、参数化绑定、索引、联表查询） | 人员 / 访客 / 记录 / 采集 / 告警持久化与统计 |
| Qt Multimedia | `CameraWidget`：`QCamera` + `QCameraViewfinder` + `QCameraImageCapture`，降级时用 `QMediaPlayer` + `QVideoWidget` | 实时预览、抓拍留证、无摄像头时演示不中断 |
| QThread | 虚拟门锁线程、通信线程、界面线程三方信号槽交互 | 网络读写不阻塞 UI；模拟器与客户端相互独立、跨线程调用排队执行 |

## 故障注入与演示要点

进入「通信监控」页，右侧故障注入面板作用于虚拟门锁：

| 操作 | 现象 |
|---|---|
| 勾选「模拟设备离线」 | 连接断开、监听停止；看板/状态栏/监控页变红并产生「设备离线」告警；取消勾选后约 1.5 秒自动重连并产生「设备恢复」告警 |
| 响应延迟设为 1500 ms | ACK 耗时列显示约 1500，未超过 2 秒，正常放行 |
| 响应延迟设为 2500 ms 或随机丢包率 100% | 触发 2 秒超时重试 2 次，最终提示「放行失败：设备响应超时（已重试 2 次）」并写告警 |
| 点「丢弃下 1 条命令」 | 下一条命令第一次无应答，2 秒后同 seq 重发成功（报文列表可见同 seq 两次发送） |
| 强制错误码设为 500 | 核验后提示「放行失败：门锁返回错误码 500：模拟故障：门锁拒绝执行」，并写「门锁错误」告警 |
| 「恢复默认」 | 清空全部故障注入，恢复正常 |

典型演示顺序：看板 → 人员登记 → 门禁核验（成功 / 失败 / 访客码 / 过期码）→ 通行记录筛选与导出 → 通信监控故障注入（离线 / 丢包 / 错误码）→ 看板告警确认。

## Git 提交约定

- 提交信息使用 `feat-` / `fix-` / `docs-` / `refactor-` / `test-` / `chore-` 前缀加中文摘要；
- 按阶段（工程骨架 → 数据库与人员 → 摄像头 → 通信层 → 门禁通行 → 访客 → 记录导出 → 通信监控 → 看板告警 → 测试与打包）分小步提交，共 30+ 次提交，记录完整开发过程；
- 构建产物、`.pro.user`、运行期数据库 / 抓拍 / 导出文件均已通过 `.gitignore` 排除。
