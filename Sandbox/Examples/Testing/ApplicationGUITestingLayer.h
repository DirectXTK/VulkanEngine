#include "Application.h"

struct UnitStarShip{
    Float2 Position{};
    Float2 Size{};
    bool Alive{false};
    Float2 Velocity{};
};
class ApplicationGUITestingLayer: public Layer{
    public:
        ApplicationGUITestingLayer();
        void OnUpdate(double deltaTime)override;
        void OnDestroy()override;
        void OnCreate()override;
        void OnRender(double deltaTime)override;
        void OnGUI()override;
        void OnEvent(Event& event)override;

    private:
        void OnKeyBoardEvent(KeyBoardEvent& event);
        void OnMouseEvent(MouseEvent& event);
        void GenerateAsteriods();

        Asset<Texture> m_GeneratedTexture{};
        bool m_PlayingGame{false};
        float m_Alpha{1.0f};
        UnitStarShip m_RocketShip{};
        std::vector<UnitStarShip> m_Asteriods{};
};