#include "gravsim/engine.hpp"
#include "raylib.h"
#include "raymath.h"
#include "rlImGui.h"
#include "imgui.h"
#include <iostream>
#include <cmath>
#include <limits>

namespace gravsim {

constexpr double SOFTENING_SQR = 1e-1;
constexpr double G = 1.0;

Engine::Engine() : m_sim_name("N-Body Gravity Sandbox Pro") {}

void Engine::initialize(size_t) {
	m_system.resize(0);
}

void Engine::compute_forces() {
	m_system.clear_accelerations();
	const size_t N = m_system.size();

	const double* const __restrict x = m_system.x.data();
	const double* const __restrict y = m_system.y.data();
	const double* const __restrict z = m_system.z.data();
	const double* const __restrict mass = m_system.mass.data();
	double* const __restrict ax = m_system.ax.data();
	double* const __restrict ay = m_system.ay.data();
	double* const __restrict az = m_system.az.data();

	for (size_t i = 0; i < N; ++i) {
		double ax_i = 0.0;
		double ay_i = 0.0;
		double az_i = 0.0;

		for (size_t j = 0; j < N; ++j) {
			if (i == j) continue;

			double dx = x[j] - x[i];
			double dy = y[j] - y[i];
			double dz = z[j] - z[i];

			double dist_sqr = dx*dx + dy*dy + dz*dz + SOFTENING_SQR;
			double inv_dist = 1.0 / std::sqrt(dist_sqr);
			double inv_dist_cube = inv_dist * inv_dist * inv_dist;

			double f = G * mass[j] * inv_dist_cube;
			ax_i += dx * f;
			ay_i += dy * f;
			az_i += dz * f;
		}
		ax[i] = ax_i;
		ay[i] = ay_i;
		az[i] = az_i;
	}
}

void Engine::integrate(double dt) {
	const size_t N = m_system.size();
	
	double scaled_dt = dt * static_cast<double>(m_time_scale);

	for (size_t i = 0; i < N; ++i) {
		m_system.vx[i] += m_system.ax[i] * scaled_dt;
		m_system.vy[i] += m_system.ay[i] * scaled_dt;
		m_system.vz[i] += m_system.az[i] * scaled_dt;
	}
	for (size_t i = 0; i < N; ++i) {
		m_system.x[i] += m_system.vx[i] * scaled_dt;
		m_system.y[i] += m_system.vy[i] * scaled_dt;
		m_system.z[i] += m_system.vz[i] * scaled_dt;

		if (m_show_trails) {
			m_system.trails[i].push_back(TracePoint{
				static_cast<float>(m_system.x[i]),
				static_cast<float>(m_system.y[i]),
				static_cast<float>(m_system.z[i])
			});
			if (m_system.trails[i].size() > m_system.MAX_TRAIL_SIZE) {
				m_system.trails[i].erase(m_system.trails[i].begin());
			}
		}
	}
}

void Engine::run(double dt) {
	const int screenWidth = 1400;
	const int screenHeight = 850;
	InitWindow(screenWidth, screenHeight, m_sim_name.c_str());

	rlImGuiSetup(true);

	Camera3D camera = { 0 };
	camera.position = Vector3{ 0.0f, 30.0f, 70.0f };
	camera.target = Vector3{ 0.0f, 0.0f, 0.0f };
	camera.up = Vector3{ 0.0f, 1.0f, 0.0f };
	camera.fovy = 60.0f;
	camera.projection = CAMERA_PERSPECTIVE;

	SetTargetFPS(60);

	while (!WindowShouldClose()) {
		if (IsKeyPressed(KEY_SPACE) && !ImGui::GetIO().WantCaptureKeyboard) {
			m_is_paused = !m_is_paused;
		}

		if (m_camera_focus && m_selected_idx != -1 && m_selected_idx < static_cast<int>(m_system.size())) {
			camera.target = Vector3{
				static_cast<float>(m_system.x[m_selected_idx]),
				static_cast<float>(m_system.y[m_selected_idx]),
				static_cast<float>(m_system.z[m_selected_idx])
			};
		}

		if (!ImGui::GetIO().WantCaptureMouse) {
			if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
				UpdateCamera(&camera, CAMERA_FREE);
			} else {
				UpdateCameraPro(&camera, 
					Vector3{
						(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * 0.5f,
						(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * 0.5f,
						(IsKeyDown(KEY_E) - IsKeyDown(KEY_Q)) * 0.5f
					}, Vector3{0,0,0}, 0.0f);
			}

			Ray ray = GetScreenToWorldRay(GetMousePosition(), camera);

			if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
				int hit_idx = -1;
				float closest_hit_dist = std::numeric_limits<float>::max();

				for (size_t i = 0; i < m_system.size(); ++i) {
					Vector3 p_pos = { static_cast<float>(m_system.x[i]), static_cast<float>(m_system.y[i]), static_cast<float>(m_system.z[i]) };
					float radius = 0.035f * static_cast<float>(std::sqrt(m_system.mass[i]));
					RayCollision collision = GetRayCollisionSphere(ray, p_pos, radius);
					if (collision.hit && collision.distance < closest_hit_dist) {
						hit_idx = static_cast<int>(i);
						closest_hit_dist = collision.distance;
					}
				}

				if (hit_idx != -1) {
					m_selected_idx = hit_idx;
				} else {
					float distance = -ray.position.y / ray.direction.y;
					if (distance > 0.0f) {
						Vector3 intersection = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
						m_is_dragging = true;
						m_drag_start_x = intersection.x;
						m_drag_start_z = intersection.z;
					}
				}
			}

			if (m_is_dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
				float distance = -ray.position.y / ray.direction.y;
				Vector3 drag_end = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
				
				double vx_init = static_cast<double>(m_drag_start_x - drag_end.x) * 0.25;
				double vz_init = static_cast<double>(m_drag_start_z - drag_end.z) * 0.25;

				m_system.append(m_drag_start_x, 0.0, m_drag_start_z, vx_init, 0.0, vz_init, 25.0);
				m_selected_idx = static_cast<int>(m_system.size() - 1);
				m_is_dragging = false;
			}

			float wheel = GetMouseWheelMove();
			if (wheel != 0.0f && m_selected_idx != -1 && m_selected_idx < static_cast<int>(m_system.size())) {
				m_system.mass[m_selected_idx] += wheel * 5.0f;
				if (m_system.mass[m_selected_idx] < 1.0) m_system.mass[m_selected_idx] = 1.0;
			}
		}

		if (!m_is_paused && m_system.size() > 0) {
			compute_forces();
			integrate(dt);
		}

		BeginDrawing();
			ClearBackground((Color){ 8, 10, 18, 255 });

			BeginMode3D(camera);
				if (m_is_dragging) {
					Ray drag_ray = GetScreenToWorldRay(GetMousePosition(), camera);
					float dist = -drag_ray.position.y / drag_ray.direction.y;
					Vector3 current_plane_pos = Vector3Add(drag_ray.position, Vector3Scale(drag_ray.direction, dist));
					
					DrawSphere(Vector3{m_drag_start_x, 0.0f, m_drag_start_z}, 0.5f, Fade((Color){ 0, 255, 255, 255 }, 0.5f));
					DrawLine3D(Vector3{m_drag_start_x, 0.0f, m_drag_start_z}, current_plane_pos, (Color){ 0, 255, 255, 255 });
				}

				const size_t N = m_system.size();
				for (size_t i = 0; i < N; ++i) {
					Vector3 p_pos = { static_cast<float>(m_system.x[i]), static_cast<float>(m_system.y[i]), static_cast<float>(m_system.z[i]) };
					float radius = 0.035f * static_cast<float>(std::sqrt(m_system.mass[i]));

					Color body_color = (Color){ 100, 200, 255, 255 };
					if (m_system.mass[i] > 200.0) body_color = RAYWHITE;
					else if (m_system.mass[i] > 100.0) body_color = (Color){ 255, 250, 150, 255 };
					else if (m_system.mass[i] > 40.0) body_color = (Color){ 255, 160, 50, 255 };

					if (m_show_shadows) {
						DrawLine3D(p_pos, Vector3{p_pos.x, 0.0f, p_pos.z}, Fade((Color){ 255, 255, 255, 255 }, 0.05f));
						DrawCircle3D(Vector3{p_pos.x, 0.0f, p_pos.z}, radius * 0.8f, Vector3{1,0,0}, 90.0f, Fade(BLACK, 0.6f));
					}

					BeginBlendMode(BLEND_ADDITIVE);
					
					if (m_show_trails && m_system.trails[i].size() > 1) {
						for (size_t t = 0; t < m_system.trails[i].size() - 1; ++t) {
							Vector3 p1 = { m_system.trails[i][t].x, m_system.trails[i][t].y, m_system.trails[i][t].z };
							Vector3 p2 = { m_system.trails[i][t+1].x, m_system.trails[i][t+1].y, m_system.trails[i][t+1].z };
							float alpha = static_cast<float>(t) / static_cast<float>(m_system.trails[i].size());
							DrawLine3D(p1, p2, Fade(body_color, alpha * 0.6f));
						}
					}

					DrawSphere(p_pos, radius * 1.8f, Fade(body_color, 0.15f));
					DrawSphere(p_pos, radius * 1.3f, Fade(body_color, 0.3f));
					
					EndBlendMode();

					DrawSphere(p_pos, radius, body_color);

					if (static_cast<int>(i) == m_selected_idx) {
						DrawSphereWires(p_pos, radius * 2.2f, 16, 16, Fade(WHITE, 0.7f));
					}
				}
			EndMode3D();

			rlImGuiBegin();

				ImGui::Begin("Global Simulation Controls");
					if (ImGui::Button(m_is_paused ? "   PLAY   " : "  PAUSE  ")) { m_is_paused = !m_is_paused; }
					ImGui::SameLine();
					if (ImGui::Button("Clear Universe")) { m_system.resize(0); m_selected_idx = -1; }
					
					ImGui::SliderFloat("Time Step Multiplier", &m_time_scale, 0.0f, 5.0f);
					ImGui::Checkbox("Show Orbital Trails", &m_show_trails);
					ImGui::Checkbox("Show Reference Planes", &m_show_shadows);
				ImGui::End();

				ImGui::Begin("Celestial Body Inspector");
					if (m_selected_idx != -1 && m_selected_idx < static_cast<int>(m_system.size())) {
						ImGui::Text("Tracking Entity ID: %d", m_selected_idx);
						ImGui::Separator();

						float mass_val = static_cast<float>(m_system.mass[m_selected_idx]);
						if (ImGui::SliderFloat("Stellar Mass", &mass_val, 1.0f, 1000.0f)) {
							m_system.mass[m_selected_idx] = static_cast<double>(mass_val);
						}

						float pos[3] = { static_cast<float>(m_system.x[m_selected_idx]), static_cast<float>(m_system.y[m_selected_idx]), static_cast<float>(m_system.z[m_selected_idx]) };
						if (ImGui::DragFloat3("Coordinates (X,Y,Z)", pos, 0.2f)) {
							m_system.x[m_selected_idx] = static_cast<double>(pos[0]);
							m_system.y[m_selected_idx] = static_cast<double>(pos[1]);
							m_system.z[m_selected_idx] = static_cast<double>(pos[2]);
						}

						float vel[3] = { static_cast<float>(m_system.vx[m_selected_idx]), static_cast<float>(m_system.vy[m_selected_idx]), static_cast<float>(m_system.vz[m_selected_idx]) };
						if (ImGui::DragFloat3("Trajectory (Vx,Vy,Vz)", vel, 0.05f)) {
							m_system.vx[m_selected_idx] = static_cast<double>(vel[0]);
							m_system.vy[m_selected_idx] = static_cast<double>(vel[1]);
							m_system.vz[m_selected_idx] = static_cast<double>(vel[2]);
						}

						ImGui::Checkbox("Lock Camera Focus on Entity", &m_camera_focus);
					} else {
						ImGui::Text("No entity tracked.\nLeft-click an existing particle to establish telemetry.");
					}
				ImGui::End();

			rlImGuiEnd();

			DrawFPS(10, 10);
			DrawText("Hold Right Click + Mouse: Look Around | WASD: Flight Navigation", 10, screenHeight - 25, 16, LIGHTGRAY);

		EndDrawing();
	}

	rlImGuiShutdown();
	CloseWindow();
}

}
