# LastTicket · 高铁智能购票与座位分配

节假日，你打算从宁波到南京旅游，火急火燎地收拾好行李才想起还没买票。打开 12306 一看，全程票已售罄。你试着分段查票，却发现同一趟车从宁波到上海、上海到无锡、无锡到常州、常州到南京，每一段都有票。

**能不能坐同一趟车到南京，途中只换一次座位？** 在下面的例子里，你可以从宁波坐 01A 到无锡东，再换到 01B，一直坐到南京南。

LastTicket 是用 C++11 编写的离线购票模拟器。它按区间记录座位占用，在所有可行行程中寻找换座次数最少的方案。演示车次 G1024、订单和余票均为虚构数据。

| 座位 | 宁波 → 上海虹桥 | 上海虹桥 → 无锡东 | 无锡东 → 常州北 | 常州北 → 南京南 |
| :--- | :---: | :---: | :---: | :---: |
| 01A | **上车** | **继续乘坐** | 已售 | 已售 |
| 01B | 已售 | 已售 | **换到此座** | **到达** |

## 在 Linux 或 WSL 运行

需要 GNU Make 和支持 C++11 的 g++。Ubuntu 或 Debian 如果缺少工具，可先运行 `sudo apt install build-essential git`。已有项目目录时，直接在该目录运行 `make demo`。

```sh
git clone https://github.com/Ausgewanderten/LastTicket.git
cd LastTicket
make demo
```

| 命令 | 用途 |
| --- | --- |
| `make` | 编译 Linux 程序到 `build/lastticket` |
| `make demo` | 启动演示，首次载入十张示例订单 |
| `make run` | 启动普通模式，首次为空车 |
| `make test` | 运行算法、订退票和重启存档测试 |
| `make clean` | 仅清理 Linux 版程序和测试二进制，保留存档与 Windows 版 |

在 WSL 中直接打开 Windows 项目时，D 盘对应 `/mnt/d`。目录含空格时用双引号包住路径。两套程序在同一目录下会共享存档。

## 在 Windows 运行

需要支持 C++11 的 MinGW-w64 g++，将其 bin 目录加入 PATH。在仓库根目录打开 PowerShell，运行下列命令。编译、测试和运行均可离线完成。

```powershell
.\build.bat
.\demo.bat
```

## 试订宁波到南京的车票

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
  01A   Ningbo -> Wuxi East
  01B   Wuxi East -> Nanjing South
```

再次运行 `make demo` 或 `demo.bat`，按 `4` 查看订单。普通模式在 Linux 使用 `make run`，Windows 使用 `.\build\lastticket.exe`。命令行采用英文和 ASCII 字符。

## 六项操作

| 输入 | 操作 | 用法 |
| --- | --- | --- |
| 1 | Seat map | 每行是一个区间。空框为空座，x 为已售 |
| 2 | Find best route | 输入出发站和到达站编号，如 `1 5`。先预览最少换座方案，输入 `y` 确认 |
| 3 | Pick a seat | 输入起终点，再指定全程座位，如 `01A`。任何一段冲突都会拒绝整笔订单 |
| 4 | All tickets | 查看所有有效订单，同一座位的相邻区间合并显示 |
| 5 | Cancel ticket | 输入订单号，如 `11`，立即释放这张订单占用的全部区间 |
| 6 | Save & exit | 保存并退出，下次启动自动恢复 |

站点依次为 **1 宁波 → 2 上海虹桥 → 3 无锡东 → 4 常州北 → 5 南京南**。
同一座位可以先卖给 1→3，再卖给 3→5。两张票在第 3 站交接，没有重叠。

## 数据与使用范围

- 普通模式读写当前目录下的 `ningbo-tickets.ltk`。演示模式使用独立的 `ningbo-demo.ltk`，首次启动从 [示例数据](data/demo.txt) 载入。关闭程序后，将 `ningbo-demo.ltk` 改名备份即可重新演示。
- 旧线路的 `tickets.ltk` 和 `demo.ltk` 保留原样。新线路使用不同的站点编号含义，不会自动载入旧订单。
- 使用菜单 6 保存。直接关闭窗口可能丢失本次修改。请勿同时打开多个进程写同一个存档。
- 固定一趟单向列车、五站、十座。每张票对应一位旅客，允许在中间站免费换座。未接入真实铁路服务、支付或用户账户。

## 构建与验证

`build.bat` 会编译主程序和测试并运行 16 组检查。还可以单独验证多次重启后的状态。

```powershell
.\build\tests.exe
.\tests\restart.ps1
```

Linux 的 `make test` 会在临时目录中验证重启和演示数据隔离，测试结束后自动清理该目录。

[类职责与动态规划](docs/design.md) · [测试记录](docs/tests.md) · [演示步骤](docs/demo.md) · [AI 使用记录](docs/ai-use.md)
