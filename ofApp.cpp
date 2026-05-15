#include "windows.h"
#include "ofMain.h"

#include <OpenGl_Context.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <WNT_Window.hxx>

#include <AIS_Shape.hxx>
#include <AIS_InteractiveContext.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepMesh_IncrementalMesh.hxx>

#include <V3d_Viewer.hxx>
#include <V3d_View.hxx>
#include <Graphic3d_Camera.hxx>

#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

class ofApp : public ofBaseApp {
public:
    void setup();
    void draw();
    void update();

    void mousePressed(ofMouseEventArgs&);
    void mouseDragged(ofMouseEventArgs&);
    void mouseReleased(ofMouseEventArgs&);
    void mouseScrolled(ofMouseEventArgs&);
};

std::shared_ptr<ofAppBaseWindow> window;
std::shared_ptr<ofApp> app;
GLFWwindow* mainWindow = nullptr;
ofGLFWWindowSettings settings{};

HWND hChild = nullptr;

int occWidth = 0;
int occHeight = 0;

int mx = 0, my = 0;
bool middleDown = false;
bool rightDown = false;

Handle(Aspect_DisplayConnection) occDisplay;
Handle(OpenGl_GraphicDriver) occDriver;
Handle(V3d_Viewer) occViewer;
Handle(V3d_View) occView;
Handle(AIS_InteractiveContext) occContext;
Handle(AIS_Shape) occShape;
Handle(WNT_Window) occWntWindow;

void ofApp::setup() {
    occWidth = ofGetWidth();
    occHeight = ofGetHeight();

    hChild = CreateWindowExW(
        0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE,
        0, 0, occWidth, occHeight,
        glfwGetWin32Window(mainWindow),
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );

    occWntWindow = new WNT_Window((Aspect_Handle)hChild);
    occWntWindow->Map();

    occDisplay = new Aspect_DisplayConnection();
    occDriver = new OpenGl_GraphicDriver(occDisplay, false);

    occViewer = new V3d_Viewer(occDriver);
    occViewer->SetDefaultLights();
    occViewer->SetLightOn();

    occView = occViewer->CreateView();
    occView->SetWindow(occWntWindow);
    occView->SetBackgroundColor(Quantity_NOC_BLACK);
    occView->SetImmediateUpdate(true);

    occView->Camera()->SetProjectionType(Graphic3d_Camera::Projection_Perspective);

    occContext = new AIS_InteractiveContext(occViewer);

    TopoDS_Shape box = BRepPrimAPI_MakeBox(100, 100, 100).Solid();
    occShape = new AIS_Shape(box);

    BRepMesh_IncrementalMesh mesh(box, 0.5, true, 0.5, true);
    mesh.Perform();

    occContext->Display(occShape, AIS_Shaded, 0, false);

    occView->FitAll(0.01, false);
    occView->Redraw();
}

void ofApp::update() {
    int w = ofGetWidth();
    int h = ofGetHeight();

    if (w != occWidth || h != occHeight) {
        occWidth = w;
        occHeight = h;

        MoveWindow(hChild, 0, 0, w, h, TRUE);

        occWntWindow->DoResize();
        occView->MustBeResized();
        occView->InvalidateImmediate();
        occView->Redraw();
    }
}

void ofApp::draw() {
    ofBackground(30);
    occView->Redraw();
}

void ofApp::mousePressed(ofMouseEventArgs& a) {
    mx = a.x;
    my = a.y;

    if (a.button == OF_MOUSE_BUTTON_LEFT) {
        middleDown = false;
        rightDown = false;
        occView->StartRotation(a.x, a.y);
    }

    if (a.button == OF_MOUSE_BUTTON_MIDDLE)
        middleDown = true;

    if (a.button == OF_MOUSE_BUTTON_RIGHT)
        rightDown = true;
}

void ofApp::mouseDragged(ofMouseEventArgs& a) {
    if (!occView) return;

    if (a.button == OF_MOUSE_BUTTON_LEFT)
        occView->Rotation(a.x, a.y);
    else if (rightDown)
        occView->Pan(a.x - mx, my - a.y);

    mx = a.x;
    my = a.y;

    occView->InvalidateImmediate();
    occView->Redraw();
}

void ofApp::mouseReleased(ofMouseEventArgs& a) {
    if (a.button == OF_MOUSE_BUTTON_MIDDLE)
        middleDown = false;

    if (a.button == OF_MOUSE_BUTTON_RIGHT)
        rightDown = false;
}

void ofApp::mouseScrolled(ofMouseEventArgs& a) {
    if (!occView) return;

    Handle(Graphic3d_Camera) cam = occView->Camera();

    gp_Pnt eye = cam->Eye();
    gp_Pnt center = cam->Center();

    gp_Vec v(center, eye);
    double dist = v.Magnitude();
    if (dist < 1e-9) return;

    v.Normalize();

    double factor = (a.scrollY > 0) ? 0.9 : 1.1;

    gp_Pnt newEye = center.Translated(v * dist * factor);

    cam->SetEye(newEye);

    occView->InvalidateImmediate();
    occView->MustBeResized();
    occView->Redraw();
}

int main(int argc, char* argv[]) {
    settings.doubleBuffering = true;
    settings.windowMode = OF_WINDOW;

    window = ofCreateWindow(settings);
    app = std::make_shared<ofApp>();

    mainWindow = ((ofAppGLFWWindow*)ofGetWindowPtr())->getGLFWWindow();

    ofRunApp(window, app);
    return ofRunMainLoop();
}