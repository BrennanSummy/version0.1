#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions_3_3_Core> // Update version if necessary
#include <QOpenGLShaderProgram>
#include <QWheelEvent>
#include <QMouseEvent>

#include "Shader.h"
#include "Mesh.h"
#include "Simulation.h"

class RenderWindow : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT
public:
    RenderWindow(QWidget* parent, double kT, double tensionFactor, double intraLayerNearestNeighbor, double crossLayerComplement, double crossLayerNearestNeighbor,
                 double crossLayerBoundaryFactor);
    ~RenderWindow();
    void drawLastAndComputeNext();
    void computeNext();
    void drawCurrentBoards();
    void recordFile(int steps, double start_kT , double end_kT, int kT_rampLength,
                    float intraNNFactor    , float intraSecondNNFactor,
                    float cComplementFactor, float cBoundaryFactor,
                    float cNNFactor);
    void setSimParams(
                      float intraNNFactor    , float intraSecondNNFactor,
                      float cComplementFactor, float cBoundaryFactor,
                      float cNNFactor
                     );
    Simulation* m_sim;

public slots:
    void sliderUpdateTemp(float sliderVal);
    void sliderUpdateTension(float sliderVal);
    void sliderUpdateNearestNeighbor(float sliderVal);
    void sliderUpdateSecondNearestNeighbor(float sliderVal);
    void sliderUpdateCrossLayerComplement(float sliderVal);
    void sliderUpdateCrossLayerNearestNeighbor(float sliderVal);
    void sliderUpdateCrossLayerBoundary(float sliderVal);
    void updateShowTop();
    void updateShowBot();
    void printToImageFile(std::string fileName="defaultImageName");

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void wheelEvent(QWheelEvent* event) override;
    void zoom(QWheelEvent* event);
    void mouseMoveEvent(QMouseEvent* event) override;
private:
    void updateVertices(std::vector<float> newVertices);
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leftMousePress(QMouseEvent* event);
    void rightMousePress(QMouseEvent* event);
    void leftMouseRelease(QMouseEvent* event);
    void rightMouseRelease(QMouseEvent* event);
    void leftMouseDrag(QMouseEvent* event);
    void rightMouseDrag(QMouseEvent* event);
    Shader* m_shader1;
    Mesh* m_mesh1;
    Texture* m_textureA;
    Texture* m_textureB;
    Texture* m_textureC;
    Texture* m_boardTopTexture;
    Texture* m_boardBotTexture;
    int m_boardTopTexLoc;
    int m_boardBotTexLoc;
    int m_texALoc;
    int m_texBLoc;
    int m_texCLoc;
    int m_indexCount;
    int m_showTopLoc;//TOPBOTTOMSELECT
    int m_showBotLoc;//TOPBOTTOMSELECT
    bool m_showTop;
    bool m_showBot;

    Position m_mouseInitPosition;
    Position m_transformedDiag={1,1};
    int m_colorSelect = 0;
    bool m_topBottomSelect = 1;
    const char m_X[3] = {'A', 'B', 'C'};
    int m_w;
    int m_h;
    // Defaults inherited by MainWindow
    double default_kT;
    double default_tension;
    double default_intraLayerNeighbor;
    double default_crossLayerNeighbor;
    double default_crossLayerBoundary;
};