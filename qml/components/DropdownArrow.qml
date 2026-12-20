import QtQuick
import QtQuick.Shapes

// Draw the same indicator even on systems without a fallback symbol font.
Shape {
    id: indicator
    property color color: "transparent"
    implicitWidth: 8
    implicitHeight: 5
    preferredRendererType: Shape.CurveRenderer
    ShapePath {
        strokeWidth: 0
        fillColor: indicator.color
        startX: 0; startY: 0
        PathLine { x: 8; y: 0 }
        PathLine { x: 4; y: 5 }
        PathLine { x: 0; y: 0 }
    }
}
