#include "MainWindow.h"


// Constructor
MainWindow::MainWindow(QWidget *parent):
QMainWindow(parent),m_recording(false),m_fileWriter(){
    std::cout << "hello?" << std::endl;
    // Basic settings
    setWindowTitle("Simulation Window");
    // Window size
    resize(1100,800);

    setupWindow();
}

// Graphical Window Setup
void MainWindow::setupWindow()
{
    // Create main splitter
    QSplitter*      splitter        = new QSplitter(Qt::Horizontal);

    m_renderArea      = new RenderWindow(this, default_kT,default_tension,default_intraLayerFirstNeighbor, default_crossLayerComplement,
                                                        default_crossLayerNeighbor,default_crossLayerBoundary);
    QWidget*        parameterArea   = new QWidget();

    // Configure parameter area
    QVBoxLayout*    parameterLayout = new QVBoxLayout(parameterArea);
    sliderMenuButton = new QToolButton();
    sliderMenuButton->setText("sliders");
    sliderMenuButton->setCheckable(true);
    sliderMenuButton->setChecked(true);
    sliderMenuButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    sliderMenuButton->setArrowType(Qt::DownArrow);
    QWidget* box = new QWidget();
    QVBoxLayout*    sliderLayout = new QVBoxLayout(box);
    //parameterLayout->setContentsMargins(0, 0, 0, 0);

    // Add parameter sliders
    //////////////////////////////////////////////////////                  Title               Min   Max  Default                          Steps
    kTSlider                        = new ParameterSlider("kT"               ,     0.01,    5, default_kT                      ,   100, parameterArea);
    nearestNeighborSlider           = new ParameterSlider("N-Neighbor factor",      0.1,    2, default_intraLayerFirstNeighbor ,   100, parameterArea);
    secondNearestNeighborSlider     = new ParameterSlider("2nd-N-Neighbor factor",  0.0,    2, default_intraLayerSecondNeighbor,   100, parameterArea);
    crossLayerComplementSlider      = new ParameterSlider("CL Complement "   ,       -1,    1, default_tension                 ,   100, parameterArea);
    crossLayerNeighborSlider        = new ParameterSlider("CL N-Neighbor"    ,       -1,    1, default_crossLayerNeighbor      ,   100, parameterArea);
    crossLayerSecondNeighborSlider  = new ParameterSlider("CL 2nd-N-Neighbor",     -0.01,  0.01, default_crossLayerNeighbor    ,   100, parameterArea);
    crossLayerBoundarySlider        = new ParameterSlider("CL Boundary"      ,     -100,  100, default_crossLayerBoundary      ,   100, parameterArea);
    framerateSlider                 = new ParameterSlider("Framerate"        ,        1,   60, default_framerate               ,    60, parameterArea);
    sliderLayout->setSpacing(20);
    parameterLayout->setSpacing(20);
    // left, top, right, bottom margins
    //sliderLayout->setContentsMargins(10,10,10,10);
    sliderLayout->addWidget(kTSlider);
    sliderLayout->addWidget(nearestNeighborSlider);
    sliderLayout->addWidget(secondNearestNeighborSlider);
    sliderLayout->addWidget(crossLayerComplementSlider);
    sliderLayout->addWidget(crossLayerNeighborSlider);
    sliderLayout->addWidget(crossLayerSecondNeighborSlider);
    sliderLayout->addWidget(crossLayerBoundarySlider);
    sliderLayout->addWidget(framerateSlider);
    parameterLayout->addWidget(sliderMenuButton);
    parameterLayout->addWidget(box);

    // Add textbox for input
    paramInputBox = new TextBox("Goofy box","Enter comma separated values to sample", this);
    parameterLayout->addWidget(paramInputBox);

    // Test button
    PushButton* testButton = new PushButton("Test Function", parameterArea);
    parameterLayout->insertWidget(2,testButton);

    // Add start/stop button
    PushButton* startStopButton = new PushButton("Start/Stop", parameterArea);
    parameterLayout->insertWidget(0,startStopButton);

    // Add check box for recording vs free param adjustment
    recordingCheckBox = new QCheckBox(parameterArea);
    recordingCheckBox->setText("Record");
    recordingCheckBox->setChecked(false);
    parameterLayout->addWidget(recordingCheckBox);

    // Add check boxes for layer showing
    QCheckBox* showTopCheckBox = new QCheckBox(parameterArea);
    QCheckBox* showBotCheckBox = new QCheckBox(parameterArea);
    showTopCheckBox->setText("Show Top");
    showTopCheckBox->setChecked(true);
    showBotCheckBox->setText("Show Bottom");
    showBotCheckBox->setChecked(true);
    parameterLayout->addWidget(showTopCheckBox);
    parameterLayout->addWidget(showBotCheckBox);

    // Add a stretch item to push other widgets up
    parameterLayout->addStretch(1);

    // Add areas to splitter
    splitter->addWidget(parameterArea);
    splitter->addWidget(m_renderArea);

    // Set initial sizes
    splitter->setSizes({100, 1000});

    // Set central widget
    setCentralWidget(splitter);


    // Make a custom timer object
    updateTimer = new UpdateTimer(this,1000/60);

    // Connect things
    // Temperature slider
    connect(kTSlider     ,&ParameterSlider::sliderHasChanged,m_renderArea,&RenderWindow::sliderUpdateTemp);

    // Nearest neighbor slider
    connect(nearestNeighborSlider,&ParameterSlider::sliderHasChanged,m_renderArea,&RenderWindow::sliderUpdateNearestNeighbor);

    // Second nearest neighbor slider
    connect(secondNearestNeighborSlider,&ParameterSlider::sliderHasChanged,m_renderArea,&RenderWindow::sliderUpdateSecondNearestNeighbor);

    // Cross layer complement slider
    connect(crossLayerComplementSlider,&ParameterSlider::sliderHasChanged,m_renderArea,&RenderWindow::sliderUpdateCrossLayerComplement);

    // Cross layer nearest neighbor slider
    connect(crossLayerNeighborSlider,&ParameterSlider::sliderHasChanged,m_renderArea,&RenderWindow::sliderUpdateCrossLayerNearestNeighbor);
    connect(crossLayerSecondNeighborSlider,&ParameterSlider::sliderHasChanged,m_renderArea->m_sim,&Simulation::updateCrossLayerSecondNearestNeighbor);

    // Cross layer boundary interference slider
    connect(crossLayerBoundarySlider,&ParameterSlider::sliderHasChanged,m_renderArea,&RenderWindow::sliderUpdateCrossLayerBoundary);

    // Framerate slider
    connect(framerateSlider,&ParameterSlider::sliderHasChanged,updateTimer,&UpdateTimer::changeInterval);

    // Connect the QTimer to the renderArea update step
    connect(updateTimer, &UpdateTimer::timeIsUp, m_renderArea, &RenderWindow::drawLastAndComputeNext);

    // Connect the start/stop signal to the QTimer
    connect(this,&MainWindow::startStopFrameTimer   ,updateTimer, &UpdateTimer::toggle);
    // Connect the start/stop button to the main window method which decides to start recording or free playing
    connect(startStopButton,&PushButton::buttonPressed   ,this, &MainWindow::startStop);
    // Start with timer connected to normal rendering
    connect(updateTimer,&UpdateTimer::timeIsUp,m_renderArea,&RenderWindow::drawLastAndComputeNext);

    // Connect test button to test function
    connect(testButton,&PushButton::buttonPressed   ,this, &MainWindow::toggleSliderShow);

    connect(sliderMenuButton, &QToolButton::toggled, box, [=](bool checked)
{
    box->setVisible(checked);
    sliderMenuButton->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
});


   // connect(startStopButton,&PushButton::buttonPressed   ,renderArea,&RenderWindow::oneKSteps);

   // Connect the textbox to the mainwindow
   connect(paramInputBox, &TextBox::paramListSignal, this, &MainWindow::receiveParameterList);

    if(DEVICE)
    {
        // Laptop
        connect(recordingCheckBox,&QCheckBox::stateChanged, this, &MainWindow::toggleRecording);//TOPBOTTOMSELECT//LAPTOP
        connect(showTopCheckBox,&QCheckBox::stateChanged, m_renderArea, &RenderWindow::updateShowTop);//TOPBOTTOMSELECT//LAPTOP
        connect(showBotCheckBox,&QCheckBox::stateChanged, m_renderArea, &RenderWindow::updateShowBot);//TOPBOTTOMSELECT//LAPTOP
    } else
    {
        // Desktop
        connect(recordingCheckBox,&QCheckBox::checkStateChanged, this, &MainWindow::toggleRecording);//TOPBOTTOMSELECT//LAPTOP
        connect(showTopCheckBox,&QCheckBox::checkStateChanged, m_renderArea, &RenderWindow::updateShowTop);//TOPBOTTOMSELECT
        connect(showBotCheckBox,&QCheckBox::checkStateChanged, m_renderArea, &RenderWindow::updateShowBot);//TOPBOTTOMSELECT
    }

    // Connect the Simulation pause/play signal to the startStopButton
    //connect(m_renderArea->m_sim,&Simulation::toggleStartStop, startStopButton, &PushButton::onPress);

    // Connect Simulation saveSnapshot to renderArea method
    connect(m_renderArea->m_sim,&Simulation::saveSnapshot,m_renderArea,&RenderWindow::printToImageFile);

    // Refresh all default values to make sure sliders match simulation, etc...
    //kTSlider->emitDefaultValue();
    //tensionSlider->emitDefaultValue();
    //neighborSlider->emitDefaultValue();
    //crossLayerNeighborSlider->emitDefaultValue();
    //crossLayerBoundarySlider->emitDefaultValue();
    //framerateSlider->emitDefaultValue();

    //std::cout << "End of Main Window Setup" << std::endl;
}

void MainWindow::toggleRecording()
{
    bool state = recordingCheckBox->isChecked();

    kTSlider                        ->setDisabled(state);
    nearestNeighborSlider           ->setDisabled(state);
    secondNearestNeighborSlider     ->setDisabled(state);
    crossLayerComplementSlider      ->setDisabled(state);
    crossLayerNeighborSlider        ->setDisabled(state);
    crossLayerSecondNeighborSlider  ->setDisabled(state);
    crossLayerBoundarySlider        ->setDisabled(state);
    framerateSlider                 ->setDisabled(state);

    std::cout<<"Sliders toggled"<<std::endl;
}

void MainWindow::toggleSliderShow()
{
    //bool state = sliderMenu->isChecked();
    //std::cout << "yo" << state << std::endl;
    //sliderMenu->setChecked(!state);
}

void MainWindow::receiveParameterList(ParameterList paramList)
{
    std::string key = paramList.name;
    parameterLists.insert({key,paramList});
    //DEBUGstd::cout << "-----------------------------------------------------------------------------" << std::endl;
    //DEBUGfor (auto iter = parameterLists.begin(); iter != parameterLists.end(); iter++)
    //DEBUG{
    //DEBUG    std::cout << iter->first << std::endl;
    //DEBUG    iter->second.print();
    //DEBUG}
    //DEBUGstd::cout << "-----------------------------------------------------------------------------" << std::endl;
}

void MainWindow::startStop()
{
    if(recordingCheckBox->isChecked() && !recordingBool)
    {
        disconnect(updateTimer);
        connect(updateTimer,&UpdateTimer::timeIsUp,this,&MainWindow::stepFileForward);
        parameterListsToParameterDictMap();
        initiateNextFile();
        recordingBool = true;
    }
    else if(!recordingCheckBox->isChecked() && recordingBool)
    {
        disconnect(updateTimer);
        connect(updateTimer,&UpdateTimer::timeIsUp,m_renderArea,&RenderWindow::drawLastAndComputeNext);
        recordingBool = false;
    }
    emit startStopFrameTimer();
}

void MainWindow::startFileRecord(ParameterDict paramDict)
{
    // set all of the params
    m_renderArea->m_sim->updateNearestNeighbor                (paramDict.dict.at("iNN" ));
    m_renderArea->m_sim->updateSecondNearestNeighbor          (paramDict.dict.at("i2NN"));
    m_renderArea->m_sim->updateCrossLayerNearestNeighbor      (paramDict.dict.at("cNN" ));
    m_renderArea->m_sim->updateCrossLayerSecondNearestNeighbor(paramDict.dict.at("c2NN"));
    m_renderArea->m_sim->updateCrossLayerComplement           (paramDict.dict.at("cC"  ));


    // Construct a name that communicates params
    std::ostringstream osStream;
    osStream << paramDict.toString() << "_dat";
    std::string newName = osStream.str();
    p("made new name");
    // Create a new file
    m_fileWriter.setNewFileName(newName);
    p("set new name");
    m_fileWriter.createFile();

}
void MainWindow::stepFileForward()
{
    // ramp down temp
    if(m_stepIndex < kT_rampLength + 1)
    {
        double kT = start_kT + (end_kT - start_kT) * (((float)m_stepIndex) / kT_rampLength);
        // send to simulation
        m_renderArea->m_sim->updateTemp(kT);
        if(m_stepIndex%grabScreenPeriodInSteps == 0)
        {
            std::ostringstream osStream;
            osStream << "logs/bulk/pics/" << m_fileWriter.getName() << "_" << m_stepIndex;
            std::string name = osStream.str(); 
            m_renderArea-> printToImageFile(name);
        }
        if((m_stepIndex < 3150) && (m_stepIndex > 2700) && (m_stepIndex%50 == 0))
        {
            std::ostringstream osStream;
            osStream << "logs/bulk/pics/" << m_fileWriter.getName() << "_" << m_stepIndex;
            std::string name = osStream.str(); 
            m_renderArea-> printToImageFile(name);
        }
        m_renderArea->drawLastAndComputeNext();
    }
    else if(kT_rampLength < m_stepIndex && m_stepIndex < readsPerFile)
    {
        m_renderArea->drawLastAndComputeNext();

        if(m_stepIndex%scanBoundsPeriodInSteps == 0)
        {
            // SCAN BOUNDARY LENGTHS
            //std::vector<int> bLengths = m_renderArea->m_sim->m_counter.boundaryScan(0);
            //std::vector<int> tLengths = m_renderArea->m_sim->m_counter.boundaryScan(1);
            // RECORD TO FILE
            //m_fileWriter.vectorToLine("b_"+std::to_string(m_stepIndex)+":",bLengths);
            //m_fileWriter.vectorToLine("t_"+std::to_string(m_stepIndex)+":",tLengths);
        }
        if(m_stepIndex%grabScreenPeriodInSteps == 0)
        {
            std::ostringstream osStream;
            osStream << "logs/bulk/pics/" << m_fileWriter.getName() << "_" << m_stepIndex;
            std::string name = osStream.str(); 
            m_renderArea-> printToImageFile(name);
        }
    }
    else
    {
        // START NEXT FILE
        p("file end");
        initiateNextFile();
    }
    m_stepIndex ++;

}

void MainWindow::initiateNextFile()
{
    m_fileIndex ++;
    m_stepIndex = 0;
    // Get the appropriate parameter dictionary
    ParameterDict paramDict = m_fileIndexToParamDict.at(m_fileIndex);
    p("retrieved param dict for next file");
    // Set params and make file
    startFileRecord(paramDict);
    p("startFileRecord finish");
    // Reset the simulation boards
    m_renderArea->m_sim->reset();
    // BOARD SAVE std::string old_name = m_fileWriter.getName();
    // BOARD SAVE m_fileWriter.setNewFileName("rand_board");
    // BOARD SAVE m_fileWriter.saveBoardArray(m_renderArea->m_sim->m_board);
    // BOARD SAVE m_fileWriter.setNewFileName(old_name);
}

void MainWindow::saveSimBoard()
{
    m_fileWriter.saveBoardArray(*m_renderArea->m_sim);
}

void MainWindow::parameterListsToParameterDictMap()
{
    // Loop through each list
    std::unordered_map<std::string,int> sizes;
    int productOfSizes = 1;
    for (auto iter = parameterLists.begin(); iter != parameterLists.end(); iter++)
    {
        int size = iter->second.parameters.size();
        sizes.insert({iter->first,size});
        productOfSizes = productOfSizes * size;
    }

    int runningProduct;
    for(int i = 0; i < productOfSizes; i++)
    {
        // Modulus and floor division to loop through
        // each thing divided by the product of those before, mod the size of itself.
        std::unordered_map<std::string,int> indexDict;
        std::unordered_map<std::string,float> paramDictProto;
        runningProduct = 1;
        for (auto iter = parameterLists.begin(); iter != parameterLists.end(); iter++)
        {
            int size = sizes.at(iter->first);
            int index = (i / runningProduct) % size;
            runningProduct = runningProduct * size;
            // BUNCH O STUFF
            paramDictProto.insert({iter->first,iter->second.parameters[index]});

        }
        ParameterDict paramDict(paramDictProto);
        m_fileIndexToParamDict.insert({i, paramDict});
        //DEBUGp(paramDict.toString());
    }
}