# LastTicket · 高铁智能购票与座位分配

**上海到南京，找不到一张能从头坐到尾的空座，还能买到票吗？**

可以。如果前半程的 01A 和后半程的 01B 都有空位，旅客可以在无锡东换座，全程仍坐同一趟车。

LastTicket 是用 C++11 编写的离线购票模拟器。它按区间记录座位占用，在所有可行行程中寻找换座次数最少的方案。演示车次 G1024、订单和余票均为虚构数据。

| 座位 | 上海虹桥 → 苏州北 | 苏州北 → 无锡东 | 无锡东 → 常州北 | 常州北 → 南京南 |
| :--- | :---: | :---: | :---: | :---: |
| 01A | **上车** | **继续乘坐** | 已售 | 已售 |
| 01B | 已售 | 已售 | **换到此座** | **到达** |

## 在 Windows 运行

需要支持 C++11 的 MinGW-w64 g++，将其 bin 目录加入 PATH。在仓库根目录打开 PowerShell，运行下列命令。编译、测试和运行均可离线完成。

```powershell
.\build.bat
.\demo.bat
```

第一次运行演示时，依次输入下面四行，每行按一次回车。

```text
2
1 5
y
6
```

程序会显示换座站，等待确认，生成订单并保存退出。

```text
Seat changes: 1
  01A   Shanghai Hongqiao -> Wuxi East
  01B   Wuxi East -> Nanjing South
```

再次打开 `demo.bat`，按 `4` 查看订单。要从空车开始，在项目根目录运行 `.\build\lastticket.exe`。命令行采用英文和 ASCII 字符，方便不同编码的 Windows 终端显示座位图。

## 六项操作

| 输入 | 操作 | 用法 |
| --- | --- | --- |
| 1 | Seat map | 每行是一个区间。空框为空座，x 为已售 |
| 2 | Find best route | 输入出发站和到达站编号，如 `1 5`。先预览最少换座方案，输入 `y` 确认 |
| 3 | Pick a seat | 输入起终点，再指定全程座位，如 `01A`。任何一段冲突都会拒绝整笔订单 |
| 4 | All tickets | 查看所有有效订单，同一座位的相邻区间合并显示 |
| 5 | Cancel ticket | 输入订单号，如 `11`，立即释放这张订单占用的全部区间 |
| 6 | Save & exit | 保存并退出，下次启动自动恢复 |

站点依次为 **1 上海虹桥 → 2 苏州北 → 3 无锡东 → 4 常州北 → 5 南京南**。
同一座位可以先卖给 1→3，再卖给 3→5。两张票在第 3 站交接，没有重叠。

## 数据与使用范围

- 普通模式读写当前目录下的 `tickets.ltk`。演示模式使用独立的 `demo.ltk`，首次启动从 [示例数据](data/demo.txt) 载入。关闭程序后，将 `demo.ltk` 改名备份即可重新演示。
- 使用菜单 6 保存。直接关闭窗口可能丢失本次修改。请勿同时打开多个进程写同一个存档。
- 固定一趟单向列车、五站、十座。每张票对应一位旅客，允许在中间站免费换座。未接入真实铁路服务、支付或用户账户。

## 构建与验证

`build.bat` 会编译主程序和测试并运行 16 组检查。还可以单独验证多次重启后的状态。

```powershell
.\build\tests.exe
.\tests\restart.ps1
```

在有 g++ 的 Linux 环境中，可在项目根目录用以下命令构建。

```sh
g++ -std=c++11 -O2 -Wall -Wextra -pedantic -Iinclude src/train.cpp src/planner.cpp src/main.cpp -o lastticket
./lastticket --demo
```

[类职责与动态规划](docs/design.md) · [测试记录](docs/tests.md) · [演示步骤](docs/demo.md) · [AI 使用记录](docs/ai-use.md)
