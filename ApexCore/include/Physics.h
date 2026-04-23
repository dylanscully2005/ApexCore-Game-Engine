#pragma once

namespace Apex {
    class Physics {
    public:
        Physics() = default;
        ~Physics() = default;

        void Initialize();
        
        // --- NEW INPUT & UPDATE METHODS ---
        void SetInputs(float throttle, float steering);
        void Step(double dt);

        // --- NEW GETTERS FOR THE UI ---
        float GetSpeedKMH() const;
        float GetHeading() const;

    private:
        // Input state
        float m_CurrentThrottle = 0.0f;
        float m_CurrentSteering = 0.0f;

        // Vehicle State (1D/2D for now)
        float m_Velocity = 0.0f;  // Meters per second
        float m_Heading = 0.0f;   // Degrees
        
        // Fake vehicle specs for testing
        const float m_EngineForce = 5000.0f; // Newtons
        const float m_VehicleMass = 1200.0f; // kg
        const float m_DragCoefficient = 0.4f;
    };
}