---@meta

---@class native_material
local M = {}

--- native_material.set_param_color(id, param_name, r, g, b, a) -> boolean
--- 递归设置节点自身及其所有后代节点的实例着色器颜色参数。
---@param id integer 节点句柄
---@param param_name string 实例着色器参数名
---@param r number 红色分量
---@param g number 绿色分量
---@param b number 蓝色分量
---@param a number alpha 分量
---@return boolean success 是否至少有一个后代节点应用成功
function M.set_param_color(id, param_name, r, g, b, a) end

--- native_material.set_param_vec3(id, param_name, x, y, z) -> boolean
--- 递归设置节点自身及其所有后代节点的实例着色器Vector3参数。
---@param id integer 节点句柄
---@param param_name string 实例着色器参数名
---@param x number X分量
---@param y number Y分量
---@param z number Z分量
---@return boolean success 是否至少有一个后代节点应用成功
function M.set_param_vec3(id, param_name, x, y, z) end

--- native_material.set_param_float(id, param_name, value) -> boolean
--- 递归设置节点自身及其所有后代节点的实例着色器float参数。
---@param id integer 节点句柄
---@param param_name string 实例着色器参数名
---@param value number 参数值
---@return boolean success 是否至少有一个后代节点应用成功
function M.set_param_float(id, param_name, value) end

--- native_material.set_global_param_float(param_name, value) -> nil
--- 设置全局着色器float参数（基于RenderingServer.global_shader_parameter_set）。
---@param param_name string 全局着色器参数名
---@param value number 参数值
function M.set_global_param_float(param_name, value) end

--- native_material.set_global_param_vec3(param_name, x, y, z) -> nil
--- 设置全局着色器Vector3参数（基于RenderingServer.global_shader_parameter_set）。
---@param param_name string 全局着色器参数名
---@param x number X分量
---@param y number Y分量
---@param z number Z分量
function M.set_global_param_vec3(param_name, x, y, z) end

--- native_material.set_global_param_color(param_name, r, g, b, a) -> nil
--- 设置全局着色器颜色参数（基于RenderingServer.global_shader_parameter_set）。
---@param param_name string 全局着色器参数名
---@param r number 红色分量
---@param g number 绿色分量
---@param b number 蓝色分量
---@param a number alpha 分量
function M.set_global_param_color(param_name, r, g, b, a) end

--- native_material.set_material_override(node_id, material_path) -> integer
--- 递归设置节点自身及其所有后代节点的 material_override 属性。
--- material_path 使用资源路径，如 "res://materials/mat_afterimage.tres"
---@param node_id integer 节点句柄
---@param material_path string 材质资源路径
---@return integer count 设置成功的 GeometryInstance3D 节点数量
function M.set_material_override(node_id, material_path) end

--- native_material.set_material_overlay(node_id, material_path) -> integer
--- 递归设置节点自身及其所有后代节点的 material_overlay 属性。
--- material_path 为 nil 时清空 overlay。
---@param node_id integer 节点句柄
---@param material_path string|nil 材质资源路径，nil表示清空overlay
---@return integer count 设置成功的 GeometryInstance3D 节点数量
function M.set_material_overlay(node_id, material_path) end

--- native_material.set_transparency(node_id, transparency) -> integer
--- 递归设置节点自身及其所有后代节点的透明度（0.0=不透明，1.0=完全透明）。
--- Decal 节点没有 transparency 属性，改为设置 albedo_mix；emission_energy 由 set_decal_emission_energy 独立控制。
---@param node_id integer 节点句柄
---@param transparency number 透明度值
---@return integer count 设置成功的节点数量
function M.set_transparency(node_id, transparency) end

--- native_material.set_decal_emission_energy(node_id, energy) -> integer
--- 递归设置节点自身及其所有后代 Decal 节点的 emission_energy。
--- 仅命中 Decal，其他节点类型忽略；energy 为绝对值，不做累乘。
---@param node_id integer 节点句柄
---@param energy number 自发光强度
---@return integer count 设置成功的 Decal 节点数量
function M.set_decal_emission_energy(node_id, energy) end

--- native_material.enable_cast_shadow(node_id, enabled) -> integer
--- 递归设置节点自身及其所有后代节点的阴影投射开关。
---@param node_id integer 节点句柄
---@param enabled boolean true=投射阴影，false=关闭阴影
---@return integer count 设置成功的 GeometryInstance3D 节点数量
function M.enable_cast_shadow(node_id, enabled) end

--- native_material.duplicate_materials(node_id) -> integer
--- 递归复制节点自身及其所有后代节点（MeshInstance3D）的 material_override 与所有 surface_override_material。
--- 浅复制材质，避免材质复用导致动画驱动产生问题。
---@param node_id integer 节点句柄
---@return integer count 处理的 MeshInstance3D 节点数量
function M.duplicate_materials(node_id) end

return M
