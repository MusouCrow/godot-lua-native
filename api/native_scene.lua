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

return M
