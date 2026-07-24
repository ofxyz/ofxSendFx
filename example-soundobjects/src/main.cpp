#include "ofMain.h"
#include "ofApp.h"

int main() {
    ofSetupOpenGL(640, 360, OF_WINDOW);
    ofRunApp(std::make_shared<ofApp>());
}
