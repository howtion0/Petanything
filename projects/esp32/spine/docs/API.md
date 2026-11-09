# C / C++ API 合约

入口：`include/openspine/openspine.h`。C++ 直接 include，头文件提供 extern C。无异常、无 C++ STL、无操作系统句柄。

| API | 用法与生命周期 |
|---|---|
| osp_set_allocator | 程序启动时、创建任何 player 前调用；alloc/free 必须成对，提供标准 malloc 对齐；全局，不可运行时切换 |
| osp_create | 输入可信且已离线验证的资产；失败返回 NULL；至少包含一个动作 |
| osp_destroy | 释放 player 内部资源，NULL 可传；不释放用户纹理 |
| osp_animation_count/name/duration | 枚举动作；名字指针属于 player；无效索引 name=NULL，duration=0 |
| osp_play | 索引、loop；重置 setup pose 和时间，成功=1；不提供动作交叉混合 |
| osp_update | 增量秒，非负有限值；每逻辑帧一次；不以毫秒传入 |
| osp_render | 清空整张目标为 background，再同步渲染；输出连续 uint16_t RGB565，width×height，无 stride 参数 |
| osp_bounds | 返回当前姿态 xmin,ymin,xmax,ymax，已翻转为屏幕 Y 向下；会使用 player 内部临时状态，不可与 render 并发 |

`osp_asset` 不负责文件读取。skeleton/atlas 在创建期间保持有效；纹理 rgb565/a8 必须直到 destroy 才能释放。简单移植可全部长期保留。纹理只支持一张 atlas page：RGB565 数值位段 R5/G6/B5，独立直通 A8（非预乘）。文件按 little-endian 打包，big-endian CPU 读取时应转换为本机 uint16_t 数值。

render 的 x/y 是模型原点对应的像素坐标，scale 是统一比例；屏幕 x=x0+模型x×scale，y=y0−模型y×scale。bounds 已是屏幕方向，拟合时不要再次翻转。空/全透明姿态可能返回初始极值，应用须检测有效边界。

调用者必须提供有效 player、非空足够大的画布和正尺寸。旧 binary reader 没有完整输入边界检查，不能作为不可信上传文件的安全解析器。JSON 检测依赖首字节 `{`，不要带 BOM 或前导空白；当前数据需骨架 hash 字符串。

支持：项目中的 Spine 2.1 region、mesh、skinnedmesh、FFD、IK、插槽附件与颜色、绘制顺序、Bezier 动画及普通/加法混合。未提供：Spine 4.x 兼容、现代 clipping/physics、事件回调、多纹理页、通用表情控制 API、自动动作混合、异步线程安全。

完整最小调用结构见 `examples/portable/player_loop.c`，board_* 是应用必须实现的示例 hooks，不是库中已有符号。
