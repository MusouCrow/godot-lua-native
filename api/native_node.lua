---@meta

---@class native_node
local M = {}

-- ============================================================================
-- 节点引用管理
-- ============================================================================

--- native_node.set_root(path) -> boolean
--- 设置根节点路径，后续创建的节点将挂载到此节点下。
---@param path string 根节点路径（如 "/root/pre_entry/pre_scene/root"）
---@return boolean success 是否设置成功
function M.set_root(path) end

--- native_node.instantiate(scene_path) -> int
--- 从场景资源路径加载并实例化节点，挂载到根节点下。
--- 注意：必须先调用 set_root 设置根节点。
---@param scene_path string 场景资源路径（如 "res://assets/char/sm_char_proto.glb"）
---@return integer id 节点句柄，失败返回 -1
function M.instantiate(scene_path) end

--- native_node.destroy(id) -> void
--- 销毁节点或释放节点记录。
--- 通过 instantiate 创建的节点会 queue_free；引用节点仅释放 native 记录。
---@param id integer 节点句柄
---@return nil id 无效时通常会被底层忽略
function M.destroy(id) end

--- native_node.get_node_by_path(path) -> int
--- 基于全局节点路径查找 Node 节点并返回句柄。若节点已注册，返回已有句柄。
---@param path string 全局节点路径（如 "/root/pre_entry/pre_scene/[entity]"）
---@return integer id 节点句柄，失败返回 -1
function M.get_node_by_path(path) end

--- native_node.get_child_by_path(id, path) -> int
--- 基于指定节点查找任意类型的子节点并返回句柄。
--- 查找失败时返回 -1，不输出错误。
---@param id integer 父节点句柄
---@param path string 子节点路径（如 "target" 或 "bones/spine"）
---@return integer child_id 子节点句柄，失败返回 -1
function M.get_child_by_path(id, path) end

--- native_node.has_child_by_path(id, path) -> boolean
--- 纯查询：判断指定节点下是否存在该路径的子节点。
--- 与 get_child_by_path 不同，不注册节点、不修改引用记录，适合作为探测接口。
---@param id integer 父节点句柄
---@param path string 子节点路径（如 "target" 或 "bones/spine"）
---@return boolean exists 存在 true；句柄无效、节点已失效或路径不存在时返回 false
function M.has_child_by_path(id, path) end

--- native_node.find_child_by_name(id, pattern, recursive?, owned?) -> int
--- 在指定节点的后代中按名称模式查找第一个匹配节点并返回句柄（等价 Godot Node::find_child）。
--- 匹配大小写敏感，支持通配：'*' 匹配任意长度，'?' 匹配单字符；按场景树顺序返回首个匹配。
--- 搜索范围为后代节点，不含节点自身；查找失败时返回 -1，不输出错误。
---@param id integer 父节点句柄
---@param pattern string 名称匹配模式（如 "spine"、"*_hand"、"bone_?"）
---@param recursive boolean (可选) 是否递归搜索全部后代，默认 true；false 时仅直接子节点
---@param owned boolean (可选) 是否仅匹配 owner 有效的后代，默认 false
---@return integer child_id 匹配到的子节点句柄，未找到或句柄无效时返回 -1
function M.find_child_by_name(id, pattern, recursive, owned) end

--- native_node.is_valid(id) -> boolean
--- 检查节点引用是否有效。
---@param id integer 节点句柄
---@return boolean valid 是否有效
function M.is_valid(id) end

-- ============================================================================
-- 信息
-- ============================================================================

--- native_node.get_name(id) -> string
--- 获取节点名称。
---@param id integer 节点句柄
---@return string name 节点名称
function M.get_name(id) end

--- native_node.get_path(id) -> string
--- 获取节点在场景树中的绝对路径（相对 SceneTree 根 /root）。
--- 与 get_node_by_path 互为反向：get_node_by_path(get_path(id)) 可还原同一节点。
--- 纯查询：不注册节点、不修改引用记录。
---@param id integer 节点句柄
---@return string path 节点绝对路径（如 "/root/pre_entry/pre_scene/[entity]/..."）；句柄无效或节点不在场景树内时返回空字符串 ""
function M.get_path(id) end

--- native_node.set_name(id, name) -> string|false
--- 设置节点名称。
--- 注意：Godot 会对同级重名自动改名，返回值即最终生效的名称，便于调用方校验是否被改名。
---@param id integer 节点句柄
---@param name string 期望的节点名称（不可为空）
---@return string|boolean result 最终生效的名称；节点句柄无效时返回 false
function M.set_name(id, name) end

--- native_node.get_type(id) -> string
--- 获取节点当前的 Godot 运行时类型。
---@param id integer 节点句柄
---@return string type 节点类型字符串（如 "Node3D"、"CharacterBody3D"、"Control"、"CanvasLayer"）
function M.get_type(id) end

--- native_node.get_child_count(id, include_internal) -> int
--- 获取节点直接子节点数量。
---@param id integer 节点句柄
---@param include_internal boolean (可选) 是否计入内部子节点，默认 false
---@return integer count 子节点数量，节点无效时返回 -1
function M.get_child_count(id, include_internal) end

--- native_node.find_registered_ancestor(node_id) -> int
--- 从给定的节点 ID 向上（含自身）查找第一个由 native_node.instantiate 创建的拥有型祖先。
--- 通过 get_child_by_path / find_child_by_name 登记的引用节点会被跳过，
--- 因此可用于从任意子节点定位其实体根节点。
---@param node_id integer 任意节点的 ObjectID（可以是未注册的）
---@return integer ancestor_id 拥有型祖先节点的 ObjectID，如果找不到返回 -1
function M.find_registered_ancestor(node_id) end

--- native_node.set_parent(node_id, parent_node_id, keep_global_transform?) -> boolean
--- 将已登记节点移动到新的已登记父节点下，等价 Godot Node::reparent。
--- 注意：目标父节点须在场景树内，且不能是自身或自身后代；节点须已有父节点。
---@param node_id integer 待移动节点句柄
---@param parent_node_id integer 目标父节点句柄
---@param keep_global_transform boolean (可选) 是否保持世界变换，默认 false
---@return boolean success 是否移动成功
function M.set_parent(node_id, parent_node_id, keep_global_transform) end

return M
