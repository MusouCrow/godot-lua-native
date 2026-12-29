#include "scene_module.h"

#include "../host/host_thread_check.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/variant.hpp>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace luagd {

static godot::ObjectID scene_field_id;

// 解析当前绑定的 FieldNode；失败时打印错误并返回 nullptr。
static godot::Node *_resolve_field(const char *p_func_name) {
	if (scene_field_id.is_null()) {
		godot::UtilityFunctions::printerr(
				"native_scene.", p_func_name,
				": field node not initialized, call init_field first");
		return nullptr;
	}

	godot::Object *object = godot::ObjectDB::get_instance(
			(uint64_t)scene_field_id);
	if (object == nullptr) {
		godot::UtilityFunctions::printerr(
				"native_scene.", p_func_name,
				": field node is no longer valid, id ", scene_field_id);
		scene_field_id = godot::ObjectID();
		return nullptr;
	}

	godot::Node *node = godot::Object::cast_to<godot::Node>(object);
	if (node == nullptr) {
		godot::UtilityFunctions::printerr(
				"native_scene.", p_func_name,
				": bound object is not a Node, id ", scene_field_id);
		return nullptr;
	}

	return node;
}

// init_field(field_node_id) -> bool
// 绑定当前场景的 FieldNode 句柄；重复调用会替换旧绑定。
static int l_init_field(lua_State *p_L) {
	if (!ensure_main_thread("native_scene.init_field")) {
		lua_pushboolean(p_L, false);
		return 1;
	}

	const int64_t raw_field_id = (int64_t)luaL_checkinteger(p_L, 1);
	if (raw_field_id <= 0) {
		godot::UtilityFunctions::printerr(
				"native_scene.init_field: invalid field node id ",
				raw_field_id);
		lua_pushboolean(p_L, false);
		return 1;
	}

	const godot::ObjectID field_id = godot::ObjectID(
			(uint64_t)raw_field_id);
	godot::Object *object = godot::ObjectDB::get_instance(
			(uint64_t)field_id);
	godot::Node *node = object != nullptr
			? godot::Object::cast_to<godot::Node>(object)
			: nullptr;
	if (node == nullptr) {
		godot::UtilityFunctions::printerr(
				"native_scene.init_field: field node is invalid, id ", field_id);
		lua_pushboolean(p_L, false);
		return 1;
	}

	const godot::StringName material_method(
			"set_pcg_material_param_float");
	const godot::StringName decal_method(
			"set_pcg_decal_emission_energy");
	if (!node->has_method(material_method)
			|| !node->has_method(decal_method)) {
		godot::UtilityFunctions::printerr(
				"native_scene.init_field: node does not expose PCG "
				"material/decal interfaces, id ", field_id);
		lua_pushboolean(p_L, false);
		return 1;
	}

	scene_field_id = field_id;
	lua_pushboolean(p_L, true);
	return 1;
}

// set_pcg_material_param_float(target_name, param_name, value) -> integer
// 按 target_name 设置 FieldNode 下全部材质副本的 float uniform，返回命中数量。
static int l_set_pcg_material_param_float(lua_State *p_L) {
	if (!ensure_main_thread("native_scene.set_pcg_material_param_float")) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const char *target_name = luaL_checkstring(p_L, 1);
	const char *param_name = luaL_checkstring(p_L, 2);
	const double value = luaL_checknumber(p_L, 3);

	godot::Node *field = _resolve_field(
			"set_pcg_material_param_float");
	if (field == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const godot::Variant result = field->call(
			godot::StringName("set_pcg_material_param_float"),
			godot::StringName(target_name),
			godot::StringName(param_name),
			value);
	if (result.get_type() != godot::Variant::INT
			&& result.get_type() != godot::Variant::FLOAT) {
		lua_pushinteger(p_L, 0);
		return 1;
	}
	lua_pushinteger(p_L, (int64_t)result);
	return 1;
}

// set_pcg_decal_emission_energy(target_name, energy) -> integer
// 按 target_name 设置 FieldNode 下全部 Decal 的 emission_energy，返回命中数量。
static int l_set_pcg_decal_emission_energy(lua_State *p_L) {
	if (!ensure_main_thread("native_scene.set_pcg_decal_emission_energy")) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const char *target_name = luaL_checkstring(p_L, 1);
	const double energy = luaL_checknumber(p_L, 2);

	godot::Node *field = _resolve_field(
			"set_pcg_decal_emission_energy");
	if (field == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const godot::Variant result = field->call(
			godot::StringName("set_pcg_decal_emission_energy"),
			godot::StringName(target_name),
			energy);
	if (result.get_type() != godot::Variant::INT
			&& result.get_type() != godot::Variant::FLOAT) {
		lua_pushinteger(p_L, 0);
		return 1;
	}
	lua_pushinteger(p_L, (int64_t)result);
	return 1;
}

static const luaL_Reg scene_funcs[] = {
	{"init_field", l_init_field},
	{"set_pcg_material_param_float", l_set_pcg_material_param_float},
	{"set_pcg_decal_emission_energy", l_set_pcg_decal_emission_energy},
	{nullptr, nullptr}
};

int luaopen_native_scene(lua_State *p_L) {
	luaL_newlib(p_L, scene_funcs);
	return 1;
}

void scene_cleanup() {
	if (!ensure_main_thread("native_scene.scene_cleanup")) {
		return;
	}
	scene_field_id = godot::ObjectID();
}

} // namespace luagd
