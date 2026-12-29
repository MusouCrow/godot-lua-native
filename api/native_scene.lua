---@meta

---@class native_scene
local M = {}

--- native_scene.init_field(field_node_id) -> boolean
--- 绑定当前场景的 FieldNode 句柄；重复调用会替换旧绑定。
--- 后续接口每次调用都会按 ObjectID 重新解析节点，节点销毁后返回 0。
---@param field_node_id integer FieldNode 节点句柄
---@return boolean success 是否绑定成功
function M.init_field(field_node_id) end

--- native_scene.set_pcg_material_param_float(target_name, param_name, value) -> integer
--- 按 target_name 设置已绑定 FieldNode 下全部材质副本的 float uniform。
---@param target_name string PCG 规则 name 目标名
---@param param_name string 材质 uniform 参数名
---@param value number 参数值（有限浮点数）
---@return integer count 命中并设置的材质数量
function M.set_pcg_material_param_float(target_name, param_name, value) end

--- native_scene.set_pcg_decal_emission_energy(target_name, energy) -> integer
--- 按 target_name 设置已绑定 FieldNode 下全部 Decal 的 emission_energy。
---@param target_name string PCG 规则 name 目标名
---@param energy number 自发光强度（绝对值）
---@return integer count 命中并设置的 Decal base RID 数量
function M.set_pcg_decal_emission_energy(target_name, energy) end

--- native_scene.get_wall_segment_count() -> integer
--- 获取当前相机地面可视范围内预处理墙线段数量；未绑定或构建失败时返回 0。
---@return integer count 当前相机视野内的墙线段数量
function M.get_wall_segment_count() end

--- native_scene.get_wall_segment_endpoints(index) -> ax, ay, az, bx, by, bz
--- 按索引获取当前相机视野内墙线段两端点世界坐标；非法索引返回 nil。
---@param index integer 0-based 线段索引（0 <= index < get_wall_segment_count()）
---@return number|nil ax 端点 A 世界坐标 X；非法索引时为 nil
---@return number|nil ay 端点 A 世界坐标 Y；非法索引时为 nil
---@return number|nil az 端点 A 世界坐标 Z；非法索引时为 nil
---@return number|nil bx 端点 B 世界坐标 X；非法索引时为 nil
---@return number|nil by 端点 B 世界坐标 Y；非法索引时为 nil
---@return number|nil bz 端点 B 世界坐标 Z；非法索引时为 nil
function M.get_wall_segment_endpoints(index) end

--- native_scene.set_wall_opacity(opacity) -> integer
--- 设置全局背面墙消隐强度（输入限制到 0..1，实际范围受 FieldMaterial 参数控制）。
---@param opacity number 目标消隐强度（0 = 不消隐，1 = 最大消隐）
---@return integer count 成功写入的 tiled 材质副本数量
function M.set_wall_opacity(opacity) end

return M
