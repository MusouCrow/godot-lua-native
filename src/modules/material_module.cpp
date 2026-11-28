#include "material_module.h"

#include "node_module.h"

#include <godot_cpp/classes/decal.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector3.hpp>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace luagd {

static godot::ObjectID _read_node_id(lua_State *p_L, int p_index) {
	return godot::ObjectID((uint64_t)luaL_checkinteger(p_L, p_index));
}

// 递归遍历节点自身及其所有后代节点，对GeometryInstance3D执行操作
template<typename Func>
static int _apply_to_self_and_descendants(godot::Node *p_root, Func p_func) {
	int count = 0;

	godot::GeometryInstance3D *self_geometry = godot::Object::cast_to<godot::GeometryInstance3D>(p_root);
	if (self_geometry != nullptr) {
		p_func(self_geometry);
		count++;
	}

	for (int64_t i = 0; i < p_root->get_child_count(); ++i) {
		godot::Node *child = p_root->get_child(i);
		if (child == nullptr) {
			continue;
		}

		count += _apply_to_self_and_descendants(child, p_func);
	}

	return count;
}

// 递归遍历节点自身及其所有后代节点，对每个节点执行返回 bool 的操作，统计命中数。
// 注意：与 _apply_to_self_and_descendants 不同，这里不限制节点类型。
template<typename Func>
static int _apply_node_to_self_and_descendants(godot::Node *p_root, Func p_func) {
	int count = 0;

	if (p_func(p_root)) {
		count++;
	}

	for (int64_t i = 0; i < p_root->get_child_count(); ++i) {
		godot::Node *child = p_root->get_child(i);
		if (child == nullptr) {
			continue;
		}

		count += _apply_node_to_self_and_descendants(child, p_func);
	}

	return count;
}

// 复制 MeshInstance3D 的 material_override 及所有 surface_override_material。
// 浅复制即可，避免材质复用导致动画驱动产生问题。
static void _duplicate_mesh_materials(godot::MeshInstance3D *p_mesh) {
	if (p_mesh == nullptr) {
		return;
	}

	godot::Ref<godot::Material> material_override = p_mesh->get_material_override();
	if (!material_override.is_null()) {
		godot::Ref<godot::Material> duplicated = material_override->duplicate(false);
		if (!duplicated.is_null()) {
			p_mesh->set_material_override(duplicated);
		}
	}

	const int32_t surface_count = p_mesh->get_surface_override_material_count();
	for (int32_t i = 0; i < surface_count; ++i) {
		godot::Ref<godot::Material> surface_material = p_mesh->get_surface_override_material(i);
		if (surface_material.is_null()) {
			continue;
		}

		godot::Ref<godot::Material> duplicated = surface_material->duplicate(false);
		if (!duplicated.is_null()) {
			p_mesh->set_surface_override_material(i, duplicated);
		}
	}
}

// 递归对节点自身及其所有后代节点设置实例着色器参数的通用模板函数
template<typename ParamType>
static bool _set_shader_parameter_to_self_and_descendants(
		godot::Node *p_root,
		const godot::StringName &p_param_name,
		const ParamType &p_value) {
	int applied_count = _apply_node_to_self_and_descendants(
			p_root,
			[&p_param_name, &p_value](godot::Node *node) {
				godot::GeometryInstance3D *geometry = godot::Object::cast_to<godot::GeometryInstance3D>(node);
				if (geometry == nullptr) {
					return false;
				}

				geometry->set_instance_shader_parameter(p_param_name, p_value);
				return true;
			});

	return applied_count > 0;
}

// set_param_color(node_id, param_name, r, g, b, a) -> bool
// 递归设置节点自身及其所有后代节点的实例着色器颜色参数。
static int l_set_param_color(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const char *param_name = luaL_checkstring(p_L, 2);
	const double r = luaL_checknumber(p_L, 3);
	const double g = luaL_checknumber(p_L, 4);
	const double b = luaL_checknumber(p_L, 5);
	const double a = luaL_checknumber(p_L, 6);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_param_color: node id is 0");
		lua_pushboolean(p_L, false);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_param_color: node is no longer valid, id ", node_id);
		lua_pushboolean(p_L, false);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushboolean(p_L, false);
		return 1;
	}

	const godot::Color color((float)r, (float)g, (float)b, (float)a);
	const godot::StringName param_name_sn(param_name);

	bool applied = _set_shader_parameter_to_self_and_descendants(root_node, param_name_sn, color);

	lua_pushboolean(p_L, applied);
	return 1;
}

// set_param_vec3(node_id, param_name, x, y, z) -> bool
// 递归设置节点自身及其所有后代节点的实例着色器Vector3参数。
static int l_set_param_vec3(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const char *param_name = luaL_checkstring(p_L, 2);
	const double x = luaL_checknumber(p_L, 3);
	const double y = luaL_checknumber(p_L, 4);
	const double z = luaL_checknumber(p_L, 5);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_param_vec3: node id is 0");
		lua_pushboolean(p_L, false);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_param_vec3: node is no longer valid, id ", node_id);
		lua_pushboolean(p_L, false);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushboolean(p_L, false);
		return 1;
	}

	const godot::Vector3 vec3((float)x, (float)y, (float)z);
	const godot::StringName param_name_sn(param_name);

	bool applied = _set_shader_parameter_to_self_and_descendants(root_node, param_name_sn, vec3);

	lua_pushboolean(p_L, applied);
	return 1;
}

// set_param_float(node_id, param_name, value) -> bool
// 递归设置节点自身及其所有后代节点的实例着色器float参数。
static int l_set_param_float(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const char *param_name = luaL_checkstring(p_L, 2);
	const double value = luaL_checknumber(p_L, 3);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_param_float: node id is 0");
		lua_pushboolean(p_L, false);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_param_float: node is no longer valid, id ", node_id);
		lua_pushboolean(p_L, false);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushboolean(p_L, false);
		return 1;
	}

	const float float_value = (float)value;
	const godot::StringName param_name_sn(param_name);

	bool applied = _set_shader_parameter_to_self_and_descendants(root_node, param_name_sn, float_value);

	lua_pushboolean(p_L, applied);
	return 1;
}

// set_material_override(node_id, material_path) -> count
// 递归设置节点自身及其所有后代节点的material_override属性。
static int l_set_material_override(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const char *material_path = luaL_checkstring(p_L, 2);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_material_override: node id is 0");
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_material_override: node is no longer valid, id ", node_id);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Ref<godot::Resource> resource = godot::ResourceLoader::get_singleton()->load(godot::String(material_path));
	if (resource.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_material_override: failed to load material: ", material_path);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Ref<godot::Material> material = resource;
	if (material.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_material_override: resource is not a Material: ", material_path);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	int count = _apply_to_self_and_descendants(root_node, [material](godot::GeometryInstance3D *geom) {
		geom->set_material_override(material);
	});

	lua_pushinteger(p_L, count);
	return 1;
}

// set_material_overlay(node_id, material_path) -> count
// 递归设置节点自身及其所有后代节点的material_overlay属性。
// material_path为nil时清空overlay。
static int l_set_material_overlay(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_material_overlay: node id is 0");
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_material_overlay: node is no longer valid, id ", node_id);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Ref<godot::Material> material;

	// material_path为nil时清空overlay，否则加载材质资源
	if (!lua_isnoneornil(p_L, 2)) {
		const char *material_path = luaL_checkstring(p_L, 2);

		godot::Ref<godot::Resource> resource = godot::ResourceLoader::get_singleton()->load(godot::String(material_path));
		if (resource.is_null()) {
			godot::UtilityFunctions::printerr("native_material.set_material_overlay: failed to load material: ", material_path);
			lua_pushinteger(p_L, 0);
			return 1;
		}

		material = resource;
		if (material.is_null()) {
			godot::UtilityFunctions::printerr("native_material.set_material_overlay: resource is not a Material: ", material_path);
			lua_pushinteger(p_L, 0);
			return 1;
		}
	}

	int count = _apply_to_self_and_descendants(root_node, [material](godot::GeometryInstance3D *geom) {
		geom->set_material_overlay(material);
	});

	lua_pushinteger(p_L, count);
	return 1;
}

// 对单个节点设置透明度：Decal 设置 albedo_mix，其余 GeometryInstance3D 设置 transparency。
// Decal 的 emission_energy 由 set_decal_emission_energy 独立控制，本函数不修改。
// 返回：是否命中并修改了节点。
static bool _set_node_transparency(godot::Node *p_node, float p_transparency) {
	godot::Decal *decal = godot::Object::cast_to<godot::Decal>(p_node);
	if (decal != nullptr) {
		decal->set_albedo_mix(1.0f - p_transparency);
		return true;
	}

	godot::GeometryInstance3D *geometry = godot::Object::cast_to<godot::GeometryInstance3D>(p_node);
	if (geometry != nullptr) {
		geometry->set_transparency(p_transparency);
		return true;
	}

	return false;
}

// set_transparency(node_id, transparency) -> count
// 递归设置节点自身及其所有后代节点的透明度。
// Decal 节点没有 transparency 属性，改为设置 albedo_mix。
static int l_set_transparency(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const double transparency = luaL_checknumber(p_L, 2);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_transparency: node id is 0");
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_transparency: node is no longer valid, id ", node_id);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const float transparency_f = (float)transparency;
	int count = _apply_node_to_self_and_descendants(root_node, [transparency_f](godot::Node *node) {
		return _set_node_transparency(node, transparency_f);
	});

	lua_pushinteger(p_L, count);
	return 1;
}

// set_decal_emission_energy(node_id, energy) -> count
// 递归设置节点自身及其所有后代 Decal 节点的 emission_energy。
// 仅命中 Decal，其他节点类型忽略；energy 为绝对值，不做累乘。
static int l_set_decal_emission_energy(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const double energy = luaL_checknumber(p_L, 2);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.set_decal_emission_energy: node id is 0");
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.set_decal_emission_energy: node is no longer valid, id ", node_id);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const float energy_f = (float)energy;
	int count = _apply_node_to_self_and_descendants(root_node, [energy_f](godot::Node *node) {
		godot::Decal *decal = godot::Object::cast_to<godot::Decal>(node);
		if (decal == nullptr) {
			return false;
		}

		decal->set_emission_energy(energy_f);
		return true;
	});

	lua_pushinteger(p_L, count);
	return 1;
}

// enable_cast_shadow(node_id, enabled) -> count
// 递归设置节点自身及其所有后代节点的阴影投射开关。
// enabled: true=投射阴影(ON)，false=关闭阴影(OFF)。
static int l_enable_cast_shadow(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);
	const bool enabled = lua_toboolean(p_L, 2);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.enable_cast_shadow: node id is 0");
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.enable_cast_shadow: node is no longer valid, id ", node_id);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	const godot::GeometryInstance3D::ShadowCastingSetting shadow_mode = enabled
			? godot::GeometryInstance3D::SHADOW_CASTING_SETTING_ON
			: godot::GeometryInstance3D::SHADOW_CASTING_SETTING_OFF;

	int count = _apply_to_self_and_descendants(root_node, [shadow_mode](godot::GeometryInstance3D *geom) {
		geom->set_cast_shadows_setting(shadow_mode);
	});

	lua_pushinteger(p_L, count);
	return 1;
}

// duplicate_materials(node_id) -> count
// 递归复制节点自身及其所有后代节点（MeshInstance3D）的材质。
// 复制 material_override 与所有 surface_override_material，避免材质复用导致动画驱动产生问题。
static int l_duplicate_materials(lua_State *p_L) {
	const godot::ObjectID node_id = _read_node_id(p_L, 1);

	if (node_id.is_null()) {
		godot::UtilityFunctions::printerr("native_material.duplicate_materials: node id is 0");
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node3D *root_node_3d = node_resolve(node_id);
	if (root_node_3d == nullptr) {
		godot::UtilityFunctions::printerr("native_material.duplicate_materials: node is no longer valid, id ", node_id);
		lua_pushinteger(p_L, 0);
		return 1;
	}

	godot::Node *root_node = godot::Object::cast_to<godot::Node>(root_node_3d);
	if (root_node == nullptr) {
		lua_pushinteger(p_L, 0);
		return 1;
	}

	int count = _apply_node_to_self_and_descendants(root_node, [](godot::Node *node) {
		godot::MeshInstance3D *mesh = godot::Object::cast_to<godot::MeshInstance3D>(node);
		if (mesh == nullptr) {
			return false;
		}

		_duplicate_mesh_materials(mesh);
		return true;
	});

	lua_pushinteger(p_L, count);
	return 1;
}

// set_global_param_float(param_name, value) -> nil
// 设置全局着色器float参数（基于RenderingServer.global_shader_parameter_set）。
static int l_set_global_param_float(lua_State *p_L) {
	const char *param_name = luaL_checkstring(p_L, 1);
	const double value = luaL_checknumber(p_L, 2);

	const godot::StringName param_name_sn(param_name);
	godot::RenderingServer::get_singleton()->global_shader_parameter_set(param_name_sn, (float)value);
	return 0;
}

// set_global_param_vec3(param_name, x, y, z) -> nil
// 设置全局着色器Vector3参数（基于RenderingServer.global_shader_parameter_set）。
static int l_set_global_param_vec3(lua_State *p_L) {
	const char *param_name = luaL_checkstring(p_L, 1);
	const double x = luaL_checknumber(p_L, 2);
	const double y = luaL_checknumber(p_L, 3);
	const double z = luaL_checknumber(p_L, 4);

	const godot::StringName param_name_sn(param_name);
	const godot::Vector3 vec3((float)x, (float)y, (float)z);
	godot::RenderingServer::get_singleton()->global_shader_parameter_set(param_name_sn, vec3);
	return 0;
}

// set_global_param_color(param_name, r, g, b, a) -> nil
// 设置全局着色器颜色参数（基于RenderingServer.global_shader_parameter_set）。
static int l_set_global_param_color(lua_State *p_L) {
	const char *param_name = luaL_checkstring(p_L, 1);
	const double r = luaL_checknumber(p_L, 2);
	const double g = luaL_checknumber(p_L, 3);
	const double b = luaL_checknumber(p_L, 4);
	const double a = luaL_checknumber(p_L, 5);

	const godot::StringName param_name_sn(param_name);
	const godot::Color color((float)r, (float)g, (float)b, (float)a);
	godot::RenderingServer::get_singleton()->global_shader_parameter_set(param_name_sn, color);
	return 0;
}

static const luaL_Reg material_funcs[] = {
	{"set_param_color", l_set_param_color},
	{"set_param_vec3", l_set_param_vec3},
	{"set_param_float", l_set_param_float},
	{"set_global_param_float", l_set_global_param_float},
	{"set_global_param_vec3", l_set_global_param_vec3},
	{"set_global_param_color", l_set_global_param_color},
	{"set_material_override", l_set_material_override},
	{"set_material_overlay", l_set_material_overlay},
	{"set_transparency", l_set_transparency},
	{"set_decal_emission_energy", l_set_decal_emission_energy},
	{"enable_cast_shadow", l_enable_cast_shadow},
	{"duplicate_materials", l_duplicate_materials},
	{nullptr, nullptr}
};

int luaopen_native_material(lua_State *p_L) {
	luaL_newlib(p_L, material_funcs);
	return 1;
}

} // namespace luagd
