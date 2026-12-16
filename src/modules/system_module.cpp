#include "system_module.h"

#include "../host/host_thread_check.h"

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <renderdoc_app.h>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <dlfcn.h>
#endif

namespace luagd {

static RENDERDOC_API_1_1_2 *renderdoc_api = nullptr;

// 动态查找已注入进程的 RenderDoc API。
// 约束：RenderDoc 只能在图形 API 初始化前注入；未加载时返回 nullptr。
static pRENDERDOC_GetAPI get_renderdoc_get_api() {
#if defined(_WIN32)
	HMODULE module = GetModuleHandleA("renderdoc.dll");
	if (module == nullptr) {
		return nullptr;
	}
	return reinterpret_cast<pRENDERDOC_GetAPI>(
			GetProcAddress(module, "RENDERDOC_GetAPI"));
#elif defined(__linux__)
	void *module = dlopen("librenderdoc.so", RTLD_NOW | RTLD_NOLOAD);
	if (module == nullptr) {
		return nullptr;
	}
	return reinterpret_cast<pRENDERDOC_GetAPI>(
			dlsym(module, "RENDERDOC_GetAPI"));
#else
	return nullptr;
#endif
}

// 获取已加载 RenderDoc 的 in-app API，首次成功后缓存。
// 返回：RenderDoc 未加载或版本不兼容时返回 nullptr。
static RENDERDOC_API_1_1_2 *get_renderdoc_api() {
	if (renderdoc_api != nullptr) {
		return renderdoc_api;
	}

	pRENDERDOC_GetAPI get_api = get_renderdoc_get_api();
	if (get_api == nullptr) {
		return nullptr;
	}

	void *api = nullptr;
	if (get_api(eRENDERDOC_API_Version_1_1_2, &api) != 1) {
		return nullptr;
	}

	renderdoc_api = static_cast<RENDERDOC_API_1_1_2 *>(api);
	return renderdoc_api;
}

// native_system.get_name() -> string
// 返回：操作系统名称字符串（如 "Windows", "macOS", "Linux", "Android", "iOS" 等）。
// OS 不可用时返回 "Unknown"。
static int l_get_name(lua_State *p_L) {
	godot::OS *os = godot::OS::get_singleton();
	if (os == nullptr) {
		godot::UtilityFunctions::printerr("native_system.get_name: OS not available");
		lua_pushliteral(p_L, "Unknown");
		return 1;
	}

	godot::String name = os->get_name();
	godot::CharString utf8_name = name.utf8();
	lua_pushstring(p_L, utf8_name.get_data());
	return 1;
}

// native_system.get_rendering_method() -> string
// 返回当前渲染方法；OS 不可用时返回 "Unknown"。
static int l_get_rendering_method(lua_State *p_L) {
	godot::OS *os = godot::OS::get_singleton();
	if (os == nullptr) {
		godot::UtilityFunctions::printerr("native_system.get_rendering_method: OS not available");
		lua_pushliteral(p_L, "Unknown");
		return 1;
	}

	const godot::String rendering_method = godot::RenderingServer::get_singleton()->get_current_rendering_method();
	const godot::CharString utf8_rendering_method = rendering_method.utf8();
	lua_pushstring(p_L, utf8_rendering_method.get_data());
	return 1;
}

// native_system.get_unique_id() -> string
// 获取设备唯一标识符。
// 注意：该字符串在重装系统、升级或修改硬件后可能变化，不可用于持久数据加密；也可能被外部程序伪造，不可用于安全校验。
// OS 不可用时返回空串。
static int l_get_unique_id(lua_State *p_L) {
	godot::OS *os = godot::OS::get_singleton();
	if (os == nullptr) {
		godot::UtilityFunctions::printerr("native_system.get_unique_id: OS not available");
		lua_pushliteral(p_L, "");
		return 1;
	}

	godot::String unique_id = os->get_unique_id();
	lua_pushstring(p_L, unique_id.utf8().get_data());
	return 1;
}

// native_system.get_locale() -> string
// 获取宿主操作系统的区域设置（locale），与 Godot 的 OS.get_locale() 一致。
// 返回：形如 language_Script_COUNTRY_VARIANT@extra 的字符串，language 之后的部分均为可选。
// 注意：如需仅获取 2 或 3 字母语言代码，请使用 OS.get_locale_language()。
// OS 不可用时返回空串。
static int l_get_locale(lua_State *p_L) {
	godot::OS *os = godot::OS::get_singleton();
	if (os == nullptr) {
		godot::UtilityFunctions::printerr("native_system.get_locale: OS not available");
		lua_pushliteral(p_L, "");
		return 1;
	}

	godot::String locale = os->get_locale();
	lua_pushstring(p_L, locale.utf8().get_data());
	return 1;
}

// native_system.globalize_path(path) -> string
// 将 res://、user:// 等 Godot 虚拟路径转换为宿主机绝对路径。
// path 为空、无效或主线程检查失败时返回空串。
static int l_globalize_path(lua_State *p_L) {
	if (!ensure_main_thread("native_system.globalize_path")) {
		lua_pushliteral(p_L, "");
		return 1;
	}

	int argc = lua_gettop(p_L);
	if (argc < 1) {
		godot::UtilityFunctions::printerr(
				"native_system.globalize_path: expected 1 argument (string)");
		lua_pushliteral(p_L, "");
		return 1;
	}

	const char *path = luaL_checkstring(p_L, 1);
	if (path == nullptr || path[0] == '\0') {
		godot::UtilityFunctions::printerr(
				"native_system.globalize_path: path must be non-empty");
		lua_pushliteral(p_L, "");
		return 1;
	}

	godot::ProjectSettings *settings =
			godot::ProjectSettings::get_singleton();
	if (settings == nullptr) {
		godot::UtilityFunctions::printerr(
				"native_system.globalize_path: ProjectSettings not available");
		lua_pushliteral(p_L, "");
		return 1;
	}

	godot::String globalized =
			settings->globalize_path(godot::String::utf8(path));
	godot::CharString utf8_globalized = globalized.utf8();
	lua_pushstring(p_L, utf8_globalized.get_data());
	return 1;
}

// native_system.capture_frame(path_template) -> boolean
// 设置 RenderDoc 截帧路径模板并触发下一渲染帧截取。
// path_template 为不含扩展名的路径模板，RenderDoc 会自动追加帧号与 .rdc 后缀。
// 返回：已受理返回 true；RenderDoc 未加载、正在截帧或参数无效时返回 false。
static int l_capture_frame(lua_State *p_L) {
	if (!ensure_main_thread("native_system.capture_frame")) {
		lua_pushboolean(p_L, false);
		return 1;
	}

	int argc = lua_gettop(p_L);
	if (argc < 1) {
		godot::UtilityFunctions::printerr(
				"native_system.capture_frame: expected 1 argument (string)");
		lua_pushboolean(p_L, false);
		return 1;
	}

	const char *path_template = luaL_checkstring(p_L, 1);
	if (path_template == nullptr || path_template[0] == '\0') {
		godot::UtilityFunctions::printerr(
				"native_system.capture_frame: path_template must be non-empty");
		lua_pushboolean(p_L, false);
		return 1;
	}

	RENDERDOC_API_1_1_2 *api = get_renderdoc_api();
	if (api == nullptr || api->IsFrameCapturing() != 0) {
		lua_pushboolean(p_L, false);
		return 1;
	}

	api->SetCaptureFilePathTemplate(path_template);
	api->TriggerCapture();

	lua_pushboolean(p_L, true);
	return 1;
}

static const luaL_Reg system_funcs[] = {
	{"get_name", l_get_name},
	{"get_rendering_method", l_get_rendering_method},
	{"get_unique_id", l_get_unique_id},
	{"get_locale", l_get_locale},
	{"globalize_path", l_globalize_path},
	{"capture_frame", l_capture_frame},
	{nullptr, nullptr}
};

int luaopen_native_system(lua_State *p_L) {
	luaL_newlib(p_L, system_funcs);
	return 1;
}

} // namespace luagd