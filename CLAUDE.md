# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

C++ 移植版 SwfLib — 将 SWF 文件解析为结构化文档对象模型（DOM）的**只读**库。

- **原版 C# 源码**：`D:\HYTomZ\Documents\Git\SwfLib\SwfLib\SwfLib`（注意路径中有两层 `SwfLib`）。移植时以该目录为对照，C++ 侧目录/类结构大体对应，命名改为 C++ 风格；但多态容器、Visitor 签名、异常处理、标志位等因语言约束做了改写（见“与 C# 原版的设计差异”）。
- **不移植**：写入功能（C# 的 `SwfTagSerializer` / `SwfStreamWriter`）、`SwfLib.Avm2`、`SwfLib.SwfMill` 及其测试工程。
- 当前约实现 21% 的标准 Tag；未实现的 Tag 回退为 `UnknownTag`。注意：C++ 的 `UnknownTag` 丢失了原版保存的原始类型和 body 字节（`read_tag()` 对 Unknown 提前返回，`visit(UnknownTag&)` 是死路径）；见“已确认的对照差异”。
- 无单元测试。验证方式是编译 + clang 检查 + 用真实 SWF 运行 CLI 并与 FFDec 等工具对照。

## 构建与检查

```bash
# MSVC（工程根目录）
msbuild swf_reader.sln /p:Configuration=Release /p:Platform=x64
msbuild swf_reader.sln /p:Configuration=Debug /p:Platform=x64
msbuild swf_reader.sln /p:Configuration=lib /p:Platform=x64   # 静态库

# clang-cl（独立脚本，不走 sln）
build_clang.bat

# WSL clang：完整构建或仅语法检查
bash build_wsl.sh          # -std=c++23 -Wall -Wextra -Wpedantic -Werror
bash build_wsl.sh check    # 仅 -fsyntax-only，不生成目标文件

# 提交前的本地检查（包装 WSL 语法检查）
check.bat
```

- **工具链**：Visual Studio 2022 (v143)，Windows SDK 10.0；预编译依赖 zlib、liblzma 已放在仓库内。
- **预处理器定义**：`LZMA_API_STATIC;ZLIB_WINAPI`；头文件搜索路径含 `swf_reader/`、`swf_reader/liblzma/include`、`swf_reader/zlib/include`。
- **语言标准**：vcxproj 与 clang 脚本都按 C++23 设置。历史提交只移除了 `std::print`，但源码实际已使用 C++20 的 `std::derived_from`（`Shapes/Records/shape_record_reader.h:28`，且未显式 `#include <concepts>`，靠传递包含），**并非 C++17 可编译**。新增代码按 C++20/23 写，但避免依赖更高版本的标准库特性。
- **警告策略**：Release x64 开启 `TreatWarningAsError`；clang 检查带 `-Werror`；clang-tidy 在 vcxproj 的 Release/lib 配置中启用（配置在 `swf_reader/.clang-tidy`，该文件为 GBK 编码）。
- **新增 `.cpp` 时**：必须同时加入 `swf_reader/swf_reader.vcxproj` 和 `build_clang.bat` 的源文件列表；`build_wsl.sh` 会自动发现，无需修改。

## 命令行工具（my_main.cpp）

`swf_reader.exe` 是手工检查与包围盒调试工具，不属于库 API：

```bash
swf_reader.exe <swf>                            # 打印 SymbolClass 表
swf_reader.exe <swf> --root [--at N]            # 根时间轴第 N 帧的显示列表
swf_reader.exe <swf> --frame <sprite_id> [--at N]  # sprite 第 N 帧显示列表 + 全帧包围盒并集
```

`BoundsTool` 会累积 PlaceObject/RemoveObject 重建显示列表，并按 SWF 的 20 twips = 1 px 换算输出。

## 架构

### 数据流

```
SWF 文件 (二进制 istream)
  → SwfFile::read_from()                    [swf_file.cpp]
    → SwfStreamReaderExt::read_swf_file_info()   (读取 FWS/CWS/ZWS 签名、版本、长度)
    → SwfZip::decompress()                  [swf_zip.cpp]（CWS→zlib，ZWS→LZMA 原始流）
    → SwfStreamReaderExt::read_swf_header()      (frame size / rate / count)
    → 循环 TagStreamExt::read_tag_data()          (tag header + 原始 body 字节)
      → SwfTagsFactory::create(SwfTagType)        (按类型 new 具体 Tag)
      → tag.accept_visitor(deserializer, reader)  (Visitor 模式解析 body)
      → 未消费完的字节存入 tag->rest_data
  → SwfFile.tags : Vec<Box<SwfTagBase>>
```

### 两阶段 Tag 读取

`TagStreamExt::read_tag_data()` 先把 tag header（`type<<6 | short_size`，必要时读 `SI32` 长度）和整个 body 原样读出为 `SwfTagData{type, data}`，再交给 `SwfTagDeserializer::read_tag()`：

1. `factory_.create(type)` 创建对象；类型不在工厂中则直接返回 `UnknownTag`；
2. 用 body 建一个 `istringstream` 包装成 `SwfStreamReader`，调用 `accept_visitor` 解析；
3. 解析后剩余字节写入 `rest_data`，未识别字段可据此回读。

`DefineSpriteTag` 的 `visit` 在自身 body 上循环调用 `read_tag()`，因此 sprite 内部的 Tag 是完整嵌套的 DOM。

### 形状解析分层

`DefineShape*` Tag 对象只持有结果（`fill_styles`、`line_styles`、`shape_records`）；具体编解码在 `Shapes/` 下的扩展类中，按是否含 alpha、是否 Shape4 分为 RGB / RGBA / EX 三条路径：

- `FillStyleStreamExt` / `LineStyleStreamExt` — 填充/线条样式
- `ShapeRecordReader` + `ShapeRecordStreamExt` — 逐条记录（边、样式变更、End）
- `ShapeMorphing/` 与 `MorphGradients/` — 形变形状的成对起始/结束数据

### 目录与命名空间

| 目录 | 命名空间 | 内容 |
|---|---|---|
| `swf_reader/` | `swf_reader` | SwfFile、流读取器、解压、文件头 |
| `Tags/` | `swf_reader::tags` | Tag 基类、Visitor、工厂、反序列化器、DefineSprite |
| `Tags/ShapeTags/` | `...::shape_tags` | DefineShape~4 |
| `Tags/ShapeMorphingTags/` | `...::shape_morphing_tags` | DefineMorphShape~2 |
| `Tags/BitmapTags/` | `...::bitmap_tags` | JPEG/无损位图定义 |
| `Tags/ControlTags/` | `...::control_tags` | End、背景色、FileAttributes、FrameLabel、SymbolClass、场景标签 |
| `Tags/DisplayListTags/` | `...::display_list_tags` | PlaceObject~3、RemoveObject~2、ShowFrame |
| `Shapes/`（含 `Records/`、`FillStyles/`、`LineStyles/`） | `swf_reader::shapes`（子空间 `records` / `fillstyles` / `linestyles`） | 形状数据模型与读取扩展 |
| `ShapeMorphing/`（含 `MorphFillStyles/`、`MorphLineStyles/`） | `swf_reader::shape_morphing`（子空间 `morph_fillstyles` / `morph_linestyles`） | 形变填充/线条样式 |
| `MorphGradients/` | `swf_reader::morph_gradients` | 形变渐变 |
| `Filters/` | `swf_reader::filters` | 滤镜基类、工厂、读取器 |
| `Gradients/` | `swf_reader::gradients` | 渐变定义 |
| `Actions/` | `swf_reader::actions` | ActionScript 2.0 动作 |
| `ClipActions/` | `swf_reader::clip_actions` | Clip 动作 |
| `Data/` | `swf_reader::data` | Matrix、Rect、颜色、混合模式、SymbolReference、`SwfArray2D` |

### 关键设计模式

- **Visitor**：`ISwfTagVisitor<TArg, TResult>` 的每个 `visit(tag, reader)` 负责一种 Tag 的反序列化，`SwfTagDeserializer` 是唯一实现。`IShapeRecordVisitor`、`IFillStyleRgbVisitor`/`IFillStyleRgbaVisitor`、`IFilterVisitor` 同理。
- **Stream Reader**：`ISwfStreamReader` 抽象接口（按字节/位、`read_encoded_u32`、FB/SB 定点数）；`SwfStreamReader` 为具体实现；无状态的读取扩展放在 `SwfStreamReaderExt` 和各类 `*_stream_ext` 中。
- **Tag Factory**：`SwfTagsFactory::create()` 用 switch 分发；未支持类型返回 `UnknownTag`。

### 字段描述（Describe/）

只读的字段枚举层，不修改现有结构体（R6 优先）。

- `Describe/field_value.h`：trivially copyable 的 `FieldValue`（variant，含 `std::span<const u8>` 二进制视图）+ `IFieldVisitor`（`begin_struct` / `begin_list` / `field`）。
- `Describe/describe_tags.cpp`：`describe(name, SwfTagBase&)` 按 `get_type()` 分发；接入显示列表、Shape/MorphShape、Sprite、Bitmap 等描述器。
- `Describe/describe_shapes.cpp`：DefineShape/2/3/4、FillStyle、LineStyle、Gradient、ShapeRecord。
- `Describe/describe_morph_shapes.cpp`：DefineMorphShape/2、MorphFillStyle/LineStyle/Gradient，以及 start/end edge。
- `Describe/describe_sprite.cpp`：DefineSprite 及嵌套 Tag（复用通用分发器，未支持类型输出 `UnsupportedTag` 占位）。
- `Describe/describe_filters.cpp`：按 `FilterType` 分发 8 种滤镜。
- `Describe/describe_bitmaps.cpp`：7 个 Bitmap Tag；二进制字段输出为 `u8[]` 的 span 摘要，不展开字节。
- `Describe/describe_values.cpp`：Matrix/Rect/RGB/RGBA/ColorTransform。
- `Describe/text_dump.cpp`：调试与快照测试用的文本消费者。
- 多态基类的 `bool describe(...)` 返回“是否识别具体类型”；具体类型重载返回 `void`。列表/消费方用 `false` 决定输出 `<null>` 或 `UnsupportedTag`。
- 库只提供 `FieldValue`，不负责格式化；消费者在 `IFieldVisitor` 回调里转成 Godot `String`、文本或测试快照。
- `string_view` 指向解析数据，描述输出不能比 `SwfFile` 活得久（`TextDumpVisitor` 会复制成 `std::string`）。

### 与 C# 原版的设计差异

已对照原版 `D:\HYTomZ\Documents\Git\SwfLib\SwfLib\SwfLib`。差异分三类，移植时注意不要无意扩大或“修正”它们。

**语言硬约束（C++ 只能这样写）**

- **虚函数模板 → 固定签名**：C# 的 `SwfTagBase.AcceptVistor<TArg,TResult>` 是抽象泛型方法；C++ 不允许虚函数模板，`accept_visitor` 固定为 `ISwfTagVisitor<ISwfStreamReader, SwfTagBase&>`（`swf_tag_base.cpp` 保留了注释版）。所有 Visitor 接口因此实例化为具体类型。
- **`IList<T>` → `Vec<Box<T>>`**：C# 的 `Tags`、`FillStyles`、`Filters` 等直接存引用；C++ 基类会切片且无 GC，必须用 `unique_ptr`。基类因此删除拷贝、保留移动。
- **扩展方法 → 静态工具类**：C# 的 `this ISwfStreamReader` 在 C++ 中不存在，`SwfStreamReaderExt`、`TagStreamExt`、`FillStyleStreamExt` 等改为显式传 `ISwfStreamReader&`。
- **可空引用 → `nullptr` / `Option`**：C# `byte[] RestData` 与 `ColorTransformRGBA ColorTransform` 可为 null；C++ 分别用 `Option<Vec<u8>>` 和空 `Box<T>`。同一概念两种表达，原版没有这种不一致。
- **矩形数组 → `SwfArray2D<T>`**：C# `ConvolutionFilter` 用 `double[,] Matrix`；C++ 没有标准拥有型二维数组，自封装行/列 + `unique_ptr<T[]>`。
- **多接口 → 统一基类**：C# 用空的 `IShapeRecordRGB/RGBA/Ex : IShapeRecord` 标记接口；C++ 若照搬会形成菱形继承，改为单一 `IShapeRecord` + 具体 `StyleChangeShapeRecord*` 子类（对应提交“避免虚继承”）。
- **GC 生命周期 → 显式所有者**：`SwfStreamReader` 持非拥有 `istream*`，解压后的流必须由 `SwfFile::decompressed_stream_` 保活；C# 靠 GC。
- **`[Flags] enum` → `enum class` + 手写运算符**：`enum class` 默认不支持 `|/&`，每个标志类型都要重载运算符。

**主动重构（语言不强制，原版另有写法）**

- **标志位统一包装**：原版 PlaceObject2/3 的 tag 实际逐位使用 bool 属性（`[Flags]` 枚举虽存在但 tag 未使用），DefineShape4 用原始 `byte Flags` + 掩码属性，`ClipEventFlags` 是 bool 结构体；C++ 全部改成 `XxxFlag` 枚举 + `XxxFlags` 包装 + `get/set`，每个类型重复一套运算符。
- **不使用异常**：C++ 完全移除异常（提交“移除异常”），失败返回 `false`/空 `Box`/空容器并写 `std::cerr`；原版会抛 `InvalidFormatException`、`ArgumentOutOfRangeException`、`InvalidOperationException`、`EndOfStreamException`。
- **`tag_length` 是 C++ 新增**：仅用于 `reserve()` 估算，原版 `SwfTagBase` 没有该字段。
- **反序列化器复用**：C++ 整个文件共用一个 `SwfTagDeserializer`；原版 `SwfFile.ReadTags` 每个 Tag 都 `new SwfTagDeserializer(file)`。
- **`SwfFile::read_from` 返回 `Box<SwfFile>`**：失败时可为空；原版返回非空对象或抛异常。
- **可空值类型 → 标志位 + 默认值**：原版 `PlaceObject3Tag` 用 `ColorTransformRGBA?`/`ushort?`/`BlendMode?` 等可空值类型；C++ 改成普通字段 + `flags` 里的 `Has*` 判断，没有使用 `Option`。
- **形状记录读取器去泛型化**：原版是泛型基类 `ShapeRecordReader<T, TStyleChange>` 加三个派生类；C++ 改为单个非泛型 `ShapeRecordReader`，用 `template<std::derived_from<StyleChangeShapeRecord> T> read<T>()` 生成具体记录，并把读取状态作为 Visitor 参数传入。
- **Rust 风格别名**：`Box/Rc/Weak/Vec/Map/Option` 与 `boxed<T>()` 是移植脚手架，`Rc`/`Weak` 目前基本未用。

**已确认的对照差异 / 潜在问题**

- **`UnknownTag` 信息丢失**：原版工厂 `new UnknownTag(type)`，tag 保存 `_type`，Visitor 把剩余字节写入 `Data`；C++ 工厂忽略类型、`get_type()` 恒为 `Unknown`，且 `read_tag()` 对 Unknown 提前返回，`visit(UnknownTag&)` 成了死路径，`rest_data` 也不保存。需要未知 Tag 数据时应先修这里。
- **定点读取（已修正符号）**：规范定义 `FIXED` 为 32-bit 16.16 **有符号**、`FIXED8` 为 16-bit 8.8 **有符号**。`read_fixed()` / `read_fixed8()` 现已分别改用 `read_si32()` / `read_si16()`；`read_fb()` 原本就是有符号 SB。返回值仍是 `f32`，字段类型未动。原版 C# 的 `ReadFixed()` 用 `ReadInt32()`（正确），`ReadFixedPoint8()` 用 `ReadUInt16()`（自带 `//TODO: Why unsigned`）；修 `read_fixed8` **有意偏离 C# 原版**。
- **滤镜/卷积字段精度与原版不同（未改）**：原版滤镜字段全是 `double`；C++ 的 `GlowFilter` 是 `f64`，但 Bevel/DropShadow/Gradient*/Blur 仍是 `f32`，`ConvolutionFilter` 的 `divider`/`bias`/`matrix` 也是 `f32`（原版 `double`）；读取端 `read_fixed*` 返回 `f32`。
- **截断文件处理**：原版 `BinaryReader.ReadByte` 抛 `EndOfStreamException`；C++ `istream::read` 失败后局部变量未初始化（`read_ui16()` 等直接返回未赋值变量），产生不确定值。
- **`Map` = `unordered_map`**：对应原版 `Dictionary`，同样不保证顺序；需要按 depth 有序时（调试 CLI 的显示列表）使用 `std::map`。

### 新增 Tag 的接入点

1. 在对应 `Tags/*Tags/` 下新建 `<tag_name>_tag.h`，继承 `SwfTagBase` 并实现 `get_type()` 与 `accept_visitor()`；
2. 在 `Tags/i_swf_tag_visitor.h` 增加纯虚 `visit()`；
3. 在 `Tags/swf_tag_deserializer.h/.cpp` 声明并实现该 `visit()`；
4. 在 `Tags/swf_tags_factory.h` 添加工厂分支与 include；
5. 若有新的 `.cpp`，同步更新 `swf_reader.vcxproj` 与 `build_clang.bat`。

Tag 类型枚举 `Tags/swf_tag_types.h` 已完整列出所有标准类型，C# 原版字段顺序即为解析顺序。

## 代码约定

- 每个文件以 MIT 归属注释块开头（原版 C# 版权 + C++ 移植版权），并用 `#pragma once`。
- 文件名 snake_case；类名 PascalCase；函数/成员 snake_case；私有成员带尾下划线（`file_`、`factory_`）。
- 类型使用 `primitive_types.h` 的定长别名（`u8/u16/u32/u64`、`i32`、`f32`）和 `cpp_base_type.h` 的容器别名（`Box`=`unique_ptr`、`Rc`=`shared_ptr`、`Vec`=`vector`、`Map`=`unordered_map`、`Option`=`optional`），创建用 `boxed<T>(...)`。
- 多态基类删除拷贝、保留默认移动；`get`/查询类函数加 `[[nodiscard]]`。
- **不使用异常**：解析失败返回 `nullptr`/`false`/空值，并向 `std::cerr` 输出原因（`SwfFile::read_from` 失败返回空 `Box`）。
- 不引入 `std::print`（已移除），输出统一用 `std::cout`、`std::printf` 或 `std::cerr`。

## 关键文件

| 文件 | 作用 |
|---|---|
| `swf_reader/swf_file.h/.cpp` | `SwfFile::read_from()` 主流程、最终 Tag 列表 |
| `swf_reader/swf_stream_reader.h/.cpp` | 字节/位级流读取，含位缓存 |
| `swf_reader/swf_stream_reader_ext.h/.cpp` | 文件信息、文件头、Rect、Matrix 等组合读取 |
| `swf_reader/swf_zip.h/.cpp` | FWS/CWS/ZWS 解压 |
| `swf_reader/Tags/tag_stream_ext.cpp` | Tag header 与 body 提取 |
| `swf_reader/Tags/swf_tags_factory.h` | Tag 类型 → 具体类 |
| `swf_reader/Tags/swf_tag_deserializer.cpp` | 所有已支持 Tag 的解析逻辑 |
| `swf_reader/Shapes/Records/shape_record_reader.cpp` | 形状记录状态机 |
| `swf_reader/Filters/filter_factory.cpp` | 滤镜类型分发 |
| `swf_reader/Describe/` | 字段描述：Visitor、Tag/滤镜/值类型描述器、文本 dump |
| `swf_reader/my_main.cpp` | 调试 CLI 与包围盒计算 |

## Godot 集成

`sync_to_godot.bat` 用 `xcopy` 把 `swf_reader/` 同步到本机 Godot 模块目录（默认 `C:\Users\HYTomZ\Documents\Godot\Godot-build\modules\swf_reader`），并排除 Visual Studio 工程文件、`.clang-tidy`、`my_main.cpp`、`main.h`、`zlib/`、`liblzma/` 等。路径为硬编码，换机器时需修改脚本顶部变量。
