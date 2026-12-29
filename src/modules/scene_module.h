#ifndef LUAGD_SCENE_MODULE_H
#define LUAGD_SCENE_MODULE_H

struct lua_State;

namespace luagd {

// 打开 native_scene 模块。
// 提供场景级渲染参数接口：绑定 FieldNode 后按 target_name 修改 PCG 材质/Decal，
// 查询当前相机视野墙线段并设置全局背面墙消隐强度。
// 返回：在 Lua 栈上返回 1（模块表）。
int luaopen_native_scene(lua_State *p_L);

// 清理场景模块持有的绑定记录。
// 约束：只允许在主线程调用。
// 在 LuaRuntime::shutdown 之前调用。
void scene_cleanup();

} // namespace luagd

#endif // LUAGD_SCENE_MODULE_H
