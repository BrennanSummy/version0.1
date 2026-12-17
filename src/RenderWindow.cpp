#include "RenderWindow.h"
#include "Simulation.h"

RenderWindow::RenderWindow(QWidget* parent, double kT, double tensionFactor, double intraLayerNearestNeighbor, double crossLayerComplement, double crossLayerNearestNeighbor,
double crossLayerBoundaryFactor)
        : QOpenGLWidget(parent), m_shader1(nullptr), m_mesh1(nullptr),
            m_indexCount(0),default_kT(kT), default_tension(tensionFactor),
            default_intraLayerNeighbor(intraLayerNearestNeighbor),
            default_crossLayerNeighbor(crossLayerNearestNeighbor),
            default_crossLayerBoundary(crossLayerBoundaryFactor),
            m_sim(new Simulation(kT,tensionFactor,intraLayerNearestNeighbor,crossLayerComplement,crossLayerNearestNeighbor,crossLayerBoundaryFactor))
            {}

RenderWindow::~RenderWindow()
{
    m_sim->~Simulation();
    makeCurrent();
    delete m_shader1;
    delete m_mesh1;
    doneCurrent();
}

void RenderWindow::initializeGL() {
    // Initialize the OpenGL function pointers for this context
    initializeOpenGLFunctions();
    // Enable Transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    // Set background color
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f); // Dark teal background

    // 1. Initialize the Shader object and tell it which shaders to use
    std::string vPath = std::string(SHADER_PATH) + std::string("vertexShaderA.vert");
    std::string fPath = std::string(SHADER_PATH) + std::string("fragShaderDomainMapping.frag");
    QString mesh1VertShaderPath = vPath.c_str();
    QString mesh1FragShaderPath = fPath.c_str();

    m_shader1 = new Shader();
    m_shader1->loadShaders(mesh1VertShaderPath,mesh1FragShaderPath);

    char* simTopData = &m_sim->m_board[1*bArea];
    char* simBotData = &m_sim->m_board[0];

    m_shader1->bind();

    int bWidthUniformLoc = m_shader1->getShaderProgram()->uniformLocation("bWidth");
    int bHeightUniformLoc = m_shader1->getShaderProgram()->uniformLocation("bHeight");
    m_shader1->getShaderProgram()->setUniformValue(bWidthUniformLoc, m_sim->m_width);
    m_shader1->getShaderProgram()->setUniformValue(bHeightUniformLoc, m_sim->m_height);
    // Initialize with just top layer showing
    m_shader1->getShaderProgram()->setUniformValue("showTop", 1);             
    m_shader1->getShaderProgram()->setUniformValue("showBot", 1);             
    m_showTop = true;
    m_showBot = true;

    // Make texture objects
    m_boardTopTexture = new Texture(m_sim->m_width,m_sim->m_height,simTopData);
    m_boardBotTexture = new Texture(m_sim->m_width,m_sim->m_height,simBotData);

    // Set up textures ABC (unused at present)
    //m_textureA = new Texture("textures/ATop.png");
    //m_textureB = new Texture("textures/BTop.png");
    //m_textureC = new Texture("textures/CTop.png");

    //int m_texALoc = m_shader1->getShaderProgram()->uniformLocation("texA");
    //int m_texBLoc = m_shader1->getShaderProgram()->uniformLocation("texB");
    //int m_texCLoc = m_shader1->getShaderProgram()->uniformLocation("texC");

    //m_shader1->getShaderProgram()->setUniformValue(m_texALoc,1);
    //m_shader1->getShaderProgram()->setUniformValue(m_texBLoc,2);
    //m_shader1->getShaderProgram()->setUniformValue(m_texCLoc,3);

    // Get the uniform location for board texture
    int m_boardTopTexLoc = m_shader1->getShaderProgram()->uniformLocation("boardTopTexture");
    int m_boardBotTexLoc = m_shader1->getShaderProgram()->uniformLocation("boardBotTexture");

    m_shader1->getShaderProgram()->setUniformValue(m_boardTopTexLoc,0);
    m_shader1->getShaderProgram()->setUniformValue(m_boardBotTexLoc,4);

    m_shader1->release();

    // Offset the right edge of the texture to allow stairstep rendering
    float texOffset = (bHeight-1)*(0.5/((float)bWidth));

    std::vector<float> coolestVertices = {
        -1.0f           , -1.0f, 0.0f,              0.0f, 0.0f, // BLeft
         1.0f           , -1.0f, 0.0f,  1.0f + texOffset, 0.0f, // BRight
        -1.0f           ,  1.0f, 0.0f,              0.0f, 1.0f, // TLeft
         1.0f           ,  1.0f, 0.0f,  1.0f + texOffset, 1.0f  // TRight
    };

    // Set up the indices for the two triangles (will be passed to the EBO)
    std::vector<unsigned int> indices =
    {
        0,1,2, // First Triangle
        1,2,3  // Second Triangle
    };
    m_indexCount = static_cast<int>(indices.size());

    // Make a mesh object
    m_mesh1 = new Mesh();
    m_mesh1->init(coolestVertices,indices,m_shader1->getShaderProgram());
}

void RenderWindow::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
    m_w = w;
    m_h = h;
}

void RenderWindow::drawCurrentBoards()
{
    // Load current textures
    char* topTexData = &m_sim->m_board[1*bArea];
    char* botTexData = &m_sim->m_board[0];
    //char* texData = &m_sim->m_displayBoard[0][0];
    m_boardTopTexture->updateData(topTexData);
    m_boardBotTexture->updateData(botTexData);

    // Draw
    update();
}

void RenderWindow::drawLastAndComputeNext()
{
    drawCurrentBoards();
    // Compute next simulation state
    //m_sim->randomStep();
    m_sim->randomStepGPU();
}

void RenderWindow::computeNext()
{
    // Compute next simulation state
    m_sim->randomStep();
}

void RenderWindow::recordFile(int steps, double start_kT , double end_kT, int kT_rampLength,
                    float intraNNFactor    , float intraSecondNNFactor,
                    float cComplementFactor, float cBoundaryFactor,
                    float cNNFactor)
{
    // set all of the params
    setSimParams(intraNNFactor,
                 intraSecondNNFactor,
                 cComplementFactor,
                 cBoundaryFactor,
                 cNNFactor);
    drawCurrentBoards();
    // ramp down temp
    double kT_slope = (end_kT - start_kT) / kT_rampLength;
    double kT = start_kT;
    m_sim->updateTemp(kT);
    for(int stepIndex = 1; stepIndex < kT_rampLength + 1; stepIndex++)
    {
        computeNext();
        kT = start_kT + kT_slope*stepIndex;
        // send to simulation
        m_sim->updateTemp(kT);
    }

    drawCurrentBoards();
    for(int stepIndex = 0; stepIndex < steps-kT_rampLength; stepIndex++)
    {
        computeNext();
    }
    drawCurrentBoards();
}

void RenderWindow::setSimParams(
                    float intraNNFactor    , float intraSecondNNFactor,
                    float cComplementFactor, float cBoundaryFactor,
                    float cNNFactor
)
{
    m_sim->updateNearestNeighbor(intraNNFactor);
    m_sim->updateSecondNearestNeighbor(intraSecondNNFactor);
    m_sim->updateCrossLayerComplement(cComplementFactor);
    m_sim->updateCrossLayerBoundaryInterference(cBoundaryFactor);
    m_sim->updateCrossLayerNearestNeighbor(cNNFactor);
}

void RenderWindow::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Bind the shader object
    m_shader1->bind();


    // Bind the textures
    m_boardTopTexture->m_texture->bind(0);
    m_boardBotTexture->m_texture->bind(4);

    m_mesh1->draw(GL_TRIANGLES, m_indexCount);

    m_boardBotTexture->m_texture->release(4);
    m_boardTopTexture->m_texture->release(0);
}

// TODO: remove all of these (I think I can just connect the slots of the sim directly to signals in MainWindow)
void RenderWindow::sliderUpdateTemp(float sliderVal)
{
    m_sim->updateTemp(sliderVal);
}
void RenderWindow::sliderUpdateTension(float sliderVal)
{
    m_sim->updateTension(sliderVal);
}
void RenderWindow::sliderUpdateNearestNeighbor(float sliderVal)
{
    m_sim->updateNearestNeighbor(sliderVal);
}
void RenderWindow::sliderUpdateSecondNearestNeighbor(float sliderVal)
{
    m_sim->updateSecondNearestNeighbor(sliderVal);
}
void RenderWindow::sliderUpdateCrossLayerComplement(float sliderVal)
{
    m_sim->updateCrossLayerComplement(sliderVal);
}
void RenderWindow::sliderUpdateCrossLayerNearestNeighbor(float sliderVal)
{
    m_sim->updateCrossLayerNearestNeighbor(sliderVal);
}
void RenderWindow::sliderUpdateCrossLayerBoundary(float sliderVal)
{
    m_sim->updateCrossLayerBoundaryInterference(sliderVal);
}

void RenderWindow::updateShowTop()
{
    makeCurrent();
    // Bind the shader program and alert if unsuccessful
    if(!m_shader1->getShaderProgram()->bind()){std::cout << "shader not bound"<<std::endl;}
    // Toggle the appropriate boolean and update the uniform used in the fragment shader
    if(m_showTop){m_showTop=false;}
    else {m_showTop=true;}
    m_shader1->getShaderProgram()->setUniformValue("showTop",m_showTop);
    // Release and render the change
    m_shader1->release();
    paintGL();
    doneCurrent();
}
void RenderWindow::updateShowBot()
{
    makeCurrent();
    // Bind the shader program and alert if unsuccessful
    if(!m_shader1->getShaderProgram()->bind()){std::cout << "shader not bound"<<std::endl;}
    // Toggle the appropriate boolean and update the uniform used in the fragment shader
    if(m_showBot){m_showBot=false;}
    else { m_showBot=true;}
    m_shader1->getShaderProgram()->setUniformValue("showBot",m_showBot);
    // Release and render the change
    m_shader1->release();
    paintGL();
    doneCurrent();
}

void RenderWindow::updateVertices(std::vector<float> newVertices)
{
    m_mesh1->updateVertData(newVertices);
}

void RenderWindow::wheelEvent(QWheelEvent* event) 
{
    if(event->modifiers() & Qt::ShiftModifier)
    {
        std::cout << "Switched Color" << std::endl;
        m_colorSelect +=1;
        std::cout << "Color: " << m_X[m_colorSelect%3] << std::endl;
    }
    else // if no other key pressed
    {
        zoom(event);
    }
}

void RenderWindow::zoom(QWheelEvent* event) 
{
    float zoomScale;
    int wheelMove = event->angleDelta().y();
    if(wheelMove>0){zoomScale = 1.1;}
    else{zoomScale = 0.9;}
    float normX = (event->position().x())/(((float)m_w)/2) - 1;
    float normY = -((event->position().y())/(((float)m_h)/2) - 1);

    Position mousePos = {normX,normY};

    // Read current quad vertices
    std::vector<Position> globalVerts = m_mesh1->readCurrentVerts();
    // Transform those vertices into coordinates around the mouse
        // Scale those coordinates to zoom
        // Then Transform them out by adding mousePos back
    std::vector<Position> globalScaledVerts;
    for(int i = 0; i < globalVerts.size(); i++)
    {
        globalScaledVerts.push_back(  ((globalVerts[i].subtract(mousePos)).scale(zoomScale)).add(mousePos)  );
    }
    m_mesh1->writeCurrentVertsWithPositions(globalScaledVerts);
    update();

}

void RenderWindow::mousePressEvent(QMouseEvent* event)
{
    if(event->button() == Qt::RightButton)
    {
        rightMousePress(event);
    }
    else if (event->button() == Qt::LeftButton)
    {
        leftMousePress(event);
    }
}

void RenderWindow::leftMousePress(QMouseEvent* event)
{
    m_mouseInitPosition = {(float) event->position().x(),(float) -event->position().y()};
}

void RenderWindow::rightMousePress(QMouseEvent* event)
{
    if(event->modifiers() & Qt::ShiftModifier)
    {
        std::cout << "Switched Side" << std::endl;
        m_topBottomSelect = !m_topBottomSelect;
    }
}
void RenderWindow::leftMouseRelease(QMouseEvent* event)
{
    m_mesh1->loadBufferToVert();
}
void RenderWindow::rightMouseRelease(QMouseEvent* event)
{
}
void RenderWindow::leftMouseDrag(QMouseEvent* event)
{
    // For some reason the vertical axis is flipped, so take the negative
    Position mousePos = {(float) event->position().x(),(float) -event->position().y()};
    
    Position delta = mousePos.subtract(m_mouseInitPosition);

    delta = {delta.x * (2/(float)m_w), delta.y * (2/(float)m_h)};
    // move the quad vertices by that delta scaled by window resolution
    m_mesh1->additiveUpdateVertData(delta);

    update();
}
void RenderWindow::rightMouseDrag(QMouseEvent* event)
{
    float normX = (event->position().x())/(((float)m_w)/2) - 1;
    float normY = -((event->position().y())/(((float)m_h)/2) - 1);

    Position brushPos = {normX,normY};
    //brushPos.print();
    std::vector<Position> verts = m_mesh1->readCurrentVerts();
    Position bottomLeftVert  = verts[0];
    Position bottomRightVert = verts[1];
    float quadWidth = bottomRightVert.x - bottomLeftVert.x;

    Position quadPos = (brushPos.subtract(bottomLeftVert)).scale(1/quadWidth);
    int i = floor(quadPos.x * ((3*bWidth)/(2))- quadPos.y * (bHeight/2));
    int j = floor(quadPos.y * bHeight);
    //std::cout<<"("<< i <<","<< j <<")"<< std::endl;

    elementCoords elem(i,j);
    if(elem.isValid())
    {
        for (elementCoords& e: elem.getValidSurroundingElements())
        {
            m_sim->set_m_board(e,m_topBottomSelect,m_X[m_colorSelect%3]);
        }
        //std::cout<<"Setting element"<< std::endl;
        drawCurrentBoards();
    }

}

void RenderWindow::mouseReleaseEvent(QMouseEvent* event)
{
    if(event->button() == Qt::RightButton)
    {
        rightMouseRelease(event);
    }
    else if (event->button() == Qt::LeftButton)
    {
        leftMouseRelease(event);
    }
}

void RenderWindow::mouseMoveEvent(QMouseEvent* event) 
{
    if(event->buttons() == Qt::RightButton)
    {
        rightMouseDrag(event);
    }
    else if (event->buttons() == Qt::LeftButton)
    {
        leftMouseDrag(event);
    }
}

void RenderWindow::printToImageFile(std::string fileName)
{
    this->makeCurrent();
    float hwRatio = (float)(m_sim->m_height)/(m_sim->m_width);
    float texOffset =  1.0f + (2.0f/3.0f)*hwRatio;
    float size = 0.4;
    float smallW = (3.0f/2.0f)*size/hwRatio + size/4.0f;
    float smallH =             size;//*hwRatio;
    std::vector<float> zoomVertices = {
        -1.0f           ,       -1.0f, 0.0f,              0.0f, 0.0f, // BLeft
        smallW-1.0f     ,       -1.0f, 0.0f,   texOffset, 0.0f, // BRight
        -1.0f           , smallH-1.0f, 0.0f,        0.0f, 1.0f, // TLeft
        smallW-1.0f     , smallH-1.0f, 0.0f,   texOffset, 1.0f  // TRight
    };
    updateVertices(zoomVertices);
    QOpenGLFramebufferObjectFormat format;
    format.setTextureTarget(GL_TEXTURE_2D);
    QOpenGLFramebufferObject fbo(3*bWidth,2*bHeight,format);
    fbo.bind();
    paintGL();
    fbo.release();
    QImage fboImage = fbo.toImage(true);
    QString fullFName = QString::fromStdString(dir + fileName +".png");
    fboImage.save(fullFName, "PNG");
    this->doneCurrent();
}