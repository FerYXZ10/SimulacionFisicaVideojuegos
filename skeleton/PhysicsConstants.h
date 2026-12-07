#pragma once

// Constantes físicas compartidas por las escenas
constexpr float EARTH_GRAVITY = 9.81f; // Aceleración de la gravedad en la superficie terrestre (m/s^2)
constexpr float WATER_DENSITY = 1000.0f; // Densidad del agua (kg/m^3)
constexpr double IMPULSE_TIMER_EPSILON = 1e-9; // Margen para dar por terminado un impulso
constexpr float AIR_DENSITY = 1.225f; // Densidad del aire al nivel del mar (kg/m^3)
constexpr float SPHERE_DRAG_COEFFICIENT = 0.47f; // Coeficiente de arrastre C_d de una esfera
constexpr float AIR_DRAG_K2_PER_AREA = 0.5f * AIR_DENSITY * SPHERE_DRAG_COEFFICIENT; // Rozamiento cuadrático del aire por unidad de área de una esfera: 1/2 * d_aire * C_d (kg/m^3)

