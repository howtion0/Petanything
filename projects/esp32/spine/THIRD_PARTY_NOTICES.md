> 整理版路径说明：下文原 `third_party/spine21` 当前位于仓库 `.local/dependencies/esp32-spine/spine21`。公开集成包不携带运行时或角色；原 `--with-demo-assets` 打包开关已取消。Binary reader 的独立许可未核清，不能按 MIT 发布，见 INTEGRATION.md。

# 第三方与素材说明

third_party/spine21 各源文件包含 Spine Runtimes Software License Version 2.1；发行时保留原文。这里没有把它重新许可为 MIT。下面摘录项目中实际携带的许可证，来源 third_party/spine21/src/spine/Skeleton.c。

```text
/******************************************************************************
 * Spine Runtimes Software License
 * Version 2.1
 * 
 * Copyright (c) 2013, Esoteric Software
 * All rights reserved.
 * 
 * You are granted a perpetual, non-exclusive, non-sublicensable and
 * non-transferable license to install, execute and perform the Spine Runtimes
 * Software (the "Software") solely for internal use. Without the written
 * permission of Esoteric Software (typically granted by licensing Spine), you
 * may not (a) modify, translate, adapt or otherwise create derivative works,
 * improvements of the Software or develop new applications using the Software
 * or (b) remove, delete, alter or obscure any trademarks or any copyright,
 * trademark, patent or other intellectual property or proprietary rights
 * notices on or in the Software, including any copy thereof. Redistributions
 * in binary or source form must include this license and terms.
 * 
 * THIS SOFTWARE IS PROVIDED BY ESOTERIC SOFTWARE "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO
 * EVENT SHALL ESOTERIC SOFTARE BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *****************************************************************************/
```

common/runtime/SkeletonBinary.* 是随原工程使用的旧格式读取实现。ESP-IDF/BSP/LVGL 由组件管理器获取，遵循各组件自带许可。角色演示素材独立于通用代码；默认源码包不含 assets，--with-demo-assets 只用于用户现有素材的本地备份，不赋予素材新的分发权。
