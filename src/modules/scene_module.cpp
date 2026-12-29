#include "scene_module.h"

#include "../host/host_thread_check.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector3.hpp>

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
	const godot::StringName wall_count_method("get_wall_segment_count");
	const godot::StringName wall_endpoints_method(
			"get_wall_segment_endpoints");
	const godot::StringName wall_opacity_method("set_wall_opacity");
	if (!node->has_method(material_method)
			|| !node->has_method(decal_method)
			|| !node->has_method(wall_count_method)
			|| !node->has_method(wall_endpoints_method)
			|| !node->has_method(wall_opacity_method)) {
		godot::UtilityFunctions::printerr(
				"native_scene.init_field: node does not expose field "
				"render interfaces, id ", field_id);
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

// get_wall_segment_count() -> integer
// 获取当前相机地面可视范围内预处理墙线段数量；未绑定时返回 0。
static int l_get_wall_segment_count(lua_State *p_L) {
	if (!ensure_main_thread("native_scene.get_wall_segment_count")) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *field = _resolve_field("get_wall_segment_count");
	if (field == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const godot::Variant result = field->call(
			godot::StringName("get_wall_segment_count"));
	if (result.get_type() != godot::Variant::INT
			&& result.get_type() != godot::Variant::FLOAT) {
		lua_pushinteger(p_L, 0);
		return 1;
	}
	lua_pushinteger(p_L, (int64_t)result);
	return 1;
}

// get_wall_segment_endpoints(index) -> ax, ay, az, bx, by, bz or nil
// 按索引返回当前相机地面可视范围内墙线段两端点世界坐标；非法索引返回 nil。
static int l_get_wall_segment_endpoints(lua_State *p_L) {
	if (!ensure_main_thread("native_scene.get_wall_segment_endpoints")) {
		lua_pushnil(p_L);
		return 1;
	}

	const int64_t index = luaL_checkinteger(p_L, 1);
	godot::Node *field = _resolve_field("get_wall_segment_endpoints");
	if (field == nullptr) {
		lua_pushnil(p_L);
		return 1;
	}

	const godot::Variant result = field->call(
			godot::StringName("get_wall_segment_endpoints"), (int)index);
	if (result.get_type() != godot::Variant::PACKED_VECTOR3_ARRAY) {
		lua_pushnil(p_L);
		return 1;
	}
	const godot::PackedVector3Array endpoints = result;
	if (endpoints.size() != 2) {
		lua_pushnil(p_L);
		return 1;
	}
	const godot::Vector3 point_a = endpoints[0];
	const godot::Vector3 point_b = endpoints[1];
	lua_pushnumber(p_L, point_a.x);
	lua_pushnumber(p_L, point_a.y);
	lua_pushnumber(p_L, point_a.z);
	lua_pushnumber(p_L, point_b.x);
	lua_pushnumber(p_L, point_b.y);
	lua_pushnumber(p_L, point_b.z);
	return 6;
}

// set_wall_opacity(opacity) -> integer
// 设置全局背面墙消隐强度（0..1，实际范围受 FieldMaterial 参数限制），
// 返回成功写入的 tiled 材质副本数量。
static int l_set_wall_opacity(lua_State *p_L) {
	if (!ensure_main_thread("native_scene.set_wall_opacity")) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const double opacity = luaL_checknumber(p_L, 1);
	godot::Node *field = _resolve_field("set_wall_opacity");
	if (field == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const godot::Variant result = field->call(
			godot::StringName("set_wall_opacity"), opacity);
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
	{"get_wall_segment_count", l_get_wall_segment_count},
	{"get_wall_segment_endpoints", l_get_wall_segment_endpoints},
	{"set_wall_opacity", l_set_wall_opacity},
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
