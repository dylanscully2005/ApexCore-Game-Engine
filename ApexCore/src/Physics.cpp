#include "Physics.h"
#include <iostream>
#include <cmath>

namespace Apex {
    void Physics::Initialize() {
        std::cout << "[ApexCore Physics] Initialized Pacejka Tire Model (Stub)." << std::endl;
        m_Velocity = 0.0f;
        m_Heading = 0.0f;
    }

    void Physics::SetInputs(float throttle, float steering) {
        m_CurrentThrottle = throttle;
        m_CurrentSteering = steering;
    }

    void Physics::Step(double dt) {
        // 1. Calculate Forward Force (F = ma)
        float forwardForce = m_CurrentThrottle * m_EngineForce;
        
        // 2. Apply Air Drag (Drag = velocity^2 * drag_coeff)
        // We use absolute value to ensure drag always opposes movement
        float dragForce = m_Velocity * std::abs(m_Velocity) * m_DragCoefficient;
        
        // 3. Net Force and Acceleration
        float netForce = forwardForce - dragForce;
        float acceleration = netForce / m_VehicleMass;

        // 4. Integrate Velocity (v = u + at)
        m_Velocity += acceleration * static_cast<float>(dt);

        // 5. Basic Steering (Only turn if moving)
        if (std::abs(m_Velocity) > 0.1f) {
            // Turn rate scales slightly with speed for now
            float turnRate = m_CurrentSteering * 45.0f; // Degrees per second
            m_Heading += turnRate * static_cast<float>(dt);
            
            // Keep heading between 0 and 360
            if (m_Heading > 360.0f) m_Heading -= 360.0f;
            if (m_Heading < 0.0f) m_Heading += 360.0f;
        }
    }

    float Physics::GetSpeedKMH() const {
        // Convert m/s to km/h
        return m_Velocity * 3.6f;
    }

    float Physics::GetHeading() const {
        return m_Heading;
    }
}