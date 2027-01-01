# PSV CustomWarning · 十二时段开机提示

把 PS Vita 开机时的癫痫警告画面，替换成随时间变化的自定义文字提示。

原版 CustomWarning 只认一份固定文本（`custom_warning.txt`），无论几点开机都是同一段话。
本版在读取阶段加入「按小时选文案」逻辑：一天切成 12 个时段 + 1 份兜底，13 份文案各自带独立的字符画形象、语气和用词，几点开机就显示哪一套。

## 特性

- 12 时段 + 兜底，共 13 份文案，覆盖全天 24 小时
- 文案是纯文本，想改直接改 txt，不需要重新编译插件
- 每套都带字符画形象（小生物 / 牌匾 / 进度条），构图随时段变化
- 时间基准固定 UTC+8（北京时间），不受主机时区设置影响
- 分级回落：时段文件读不到 → `default.txt` → 原版单文件 `custom_warning.txt`
- 全部文案按开机语境撰写：电源按下、屏幕亮起、系统起立，不涉及游戏存档、插件、电量

## 时段对照

| 小时 | 文案文件 | 主题 |
|---|---|---|
| 00 | `late.txt` | 零点末班 |
| 01–02 | `smallhours.txt` | 凌晨被按醒 |
| 03–04 | `predawn.txt` | 黎明前 |
| 05–06 | `dawn.txt` | 天亮 |
| 07–08 | `morning.txt` | 清晨就绪 |
| 09–10 | `forenoon.txt` | 上午潜伏 |
| 11–12 | `noon.txt` | 正午 |
| 13–14 | `afternoon.txt` | 午后刚醒 |
| 15–16 | `teatime.txt` | 下午茶 |
| 17–18 | `dusk.txt` | 黄昏下沉 |
| 19–20 | `evening.txt` | 入夜 |
| 21–22 | `night.txt` | 守夜 |
| 23 | `late.txt` | 零点末班 |
| 读取失败 | `default.txt` | 兜底 |

## 文案格式

插件按 UCS-2 LE（UTF-16 Little Endian）读取，必须带 BOM `FF FE`，否则会显示成乱码或直接回落。

- 编码：UTF-16 LE
- BOM：`FF FE`
- 换行：CRLF
- 每行建议不超过 18 个全角字符，超长会被截断
- 字符画只用 PSV 日文字库里的稳妥字符：`∧ ＿ ￣ ＼ ／ ｜ ━ ▉ ┏ ┓ ┗ ┛ ┃ ～ ・ ω`

## 安装

1. **先备份**，改开机画面属于不可逆操作里最容易救的那类，但备份仍然必要：
   - `ur0:tai/custom_warning.suprx`
   - `ur0:tai/custom_warning.txt`
2. 把 `plugin/custom_warning.suprx` 传到 `ur0:tai/custom_warning.suprx`（覆盖原文件）
3. 建目录 `ur0:tai/custom_warning/`，把 `texts/` 下 13 个 txt 全部传进去
4. 确认 `ur0:/tai/config.txt` 的 `_main` 段里有这一行（没有就加）：
   ```
   ur0:tai/custom_warning.suprx
   ```
5. 完整重启一次。文案在 SceShell 加载 PAF 时读取一次，改完不重启不生效。

## 卸载 / 回滚

- 换回原版：把 `source_backup/custom_warning.suprx.orig` 改名为 `custom_warning.suprx` 覆盖回去，重启
- 只想换文案：直接改 `ur0:tai/custom_warning/*.txt`，注意保持 UTF-16 LE + BOM，重启生效
- 完全不要这个插件：从 `config.txt` 注释掉加载行，重启

## 已知限制

- 读时逻辑固定 UTC+8。若主机时钟本身被设成别的值（不只是时区设错），显示的时段会跟着偏，需要改源码里的 `480` 偏移量重新编译
- 单套 7–8 行，接近开机提示画面的行数上限，尚未在所有机型上验证是否完整显示；若出现截断，删掉一行即可
- 文案内的时段描述是写死的（如「三点四十」「七点」），改时间基准后需要自行同步修改

## 来源

本版基于 TheOfficialFloW 的 VitaTweaks 项目 `CustomWarning` 改造，原版仅支持单文件固定文本。改造内容为时段查表与时区偏移，源码见 `src/`。

编译需要 vitasdk，`src/build.bat` 为实际使用的构建命令（arm-vita-eabi-gcc → vita-elf-create → vita-make-fself）。