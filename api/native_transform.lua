---@meta

---@class native_transform
local M = {}

--- native_transform.set_position(id, x, y, z?, is_global?) -> void
--- 设置节点位置。
--- Node3D: 需要 x, y, z 三个参数，第 5 个参数为 is_global。
--- Control / Node2D: 需要 x, y 两个参数，控制是否使用全局坐标。
---@param id integer 节点句柄
---@param x number X 坐标
---@param y number Y 坐标
---@param z? number Z 坐标（Control / Node2D 可省略）
---@param is_global? boolean true 为世界坐标，false 为局部坐标
function M.set_position(id, x, y, z, is_global) end

--- native_transform.get_position(id, is_global?) -> number, number, number | number, number
--- 获取节点位置。
--- Node3D 返回 (x, y, z)，Control / Node2D 返回 (x, y)。
---@param id integer 节点句柄
---@param is_global? boolean true 为世界坐标，false 为局部坐标
---@return number x
---@return number y
---@return number? z Node3D 返回 z，Control / Node2D 不返回
function M.get_position(id, is_global) end

--- native_transform.get_scale(id, is_global?) -> number, number, number | number, number
--- 获取节点缩放。
--- Node3D 返回 (x, y, z) 支持 is_global，Control / Node2D 返回 (x, y) 且 is_global 被忽略。
---@param id integer 节点句柄
---@param is_global? boolean Node3D: true 为世界缩放，false 为局部缩放；Control / Node2D 忽略此参数
---@return number x
---@return number y
---@return number? z Node3D 返回 z，Control / Node2D 不返回
function M.get_scale(id, is_global) end

--- native_transform.set_scale(id, x, y, z?) -> void
--- 设置节点缩放（局部）。
--- Node3D 需要 x, y, z 三个参数，Control / Node2D 需要 x, y 两个参数。
---@param id integer 节点句柄
---@param x number X 缩放
---@param y number Y 缩放
---@param z? number Z 缩放（Control / Node2D 可省略）
function M.set_scale(id, x, y, z) end

--- native_transform.set_rotation(id, x, y, z, is_global) -> void
--- 设置节点旋转（度数）。
---@param id integer 节点句柄
---@param x number X 轴旋转
---@param y number Y 轴旋转
---@param z number Z 轴旋转
---@param is_global? boolean true 为世界旋转，false 为局部旋转
function M.set_rotation(id, x, y, z, is_global) end

--- native_transform.get_rotation(id, is_global) -> number, number, number
--- 获取节点旋转（度数）。
---@param id integer 节点句柄
---@param is_global? boolean true 为世界旋转，false 为局部旋转
---@return number x
---@return number y
---@return number z
function M.get_rotation(id, is_global) end

--- native_transform.set_rotation_2d(id, degrees) -> void
--- 设置 Control 节点绕 pivot 的旋转（度数）。
---@param id integer 节点句柄，必须是 Control
---@param degrees number 旋转角度（度数，正值顺时针）
function M.set_rotation_2d(id, degrees) end

--- native_transform.get_rotation_2d(id) -> number
--- 获取 Control 节点绕 pivot 的旋转（度数）。
---@param id integer 节点句柄，必须是 Control
---@return number degrees 旋转角度（度数）；节点不是 Control 时返回 0
function M.get_rotation_2d(id) end

--- native_transform.look_at(id, target_x, target_y, target_z, use_model_front) -> void
--- 使节点朝向目标位置。
---@param id integer 节点句柄
---@param target_x number 目标 X 坐标
---@param target_y number 目标 Y 坐标
---@param target_z number 目标 Z 坐标
---@param use_model_front? boolean true 时 +Z 指向目标，false 时 -Z 指向目标
function M.look_at(id, target_x, target_y, target_z, use_model_front) end

--- native_transform.get_forward(id, is_global, use_model_front) -> number, number, number
--- 获取节点前向向量。
---@param id integer 节点句柄
---@param is_global? boolean true 为世界空间前向，false 为局部前向
---@param use_model_front? boolean true 返回 +Z，false 返回 -Z
---@return number x
---@return number y
---@return number z
function M.get_forward(id, is_global, use_model_front) end

return M
