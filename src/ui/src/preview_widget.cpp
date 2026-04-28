#include "ui/preview_widget.hpp"
#include "diagnostics/logger.hpp"
#include <QPainter>
#include <QResizeEvent>
#include <QWindow>

#ifdef _WIN32
#include <windows.h>
#endif

namespace captura {

PreviewWidget::PreviewWidget(QWidget* parent)
    : QWidget(parent)
    , renderer_(std::make_unique<capture::D3D11Renderer>())
{
    setMinimumSize(640, 480);
    
    // Configures the widget to use native rendering (D3D11)
    setAttribute(Qt::WA_PaintOnScreen, true);
    setAttribute(Qt::WA_NativeWindow, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    
    setStyleSheet("background-color: #1E1E1E;");
}

PreviewWidget::~PreviewWidget() {
    if (renderer_) {
        renderer_->cleanup();
    }
}

bool PreviewWidget::initialize_renderer() {
    if (renderer_initialized_) {
        return true;
    }
    
    // Gets the native window handle (HWND on Windows)
    HWND hwnd = reinterpret_cast<HWND>(winId());
    if (!hwnd) {
        LOG_ERROR("Falha ao obter HWND do widget");
        return false;
    }
    
    LOG_DEBUG("Inicializando D3D11Renderer com HWND: {}", reinterpret_cast<void*>(hwnd));
    
    auto result = renderer_->initialize(hwnd, width(), height());
    if (result.isErr()) {
        LOG_ERROR("Falha ao inicializar D3D11Renderer: {}", result.error().message);
        return false;
    }
    
    renderer_initialized_ = true;
    LOG_INFO("D3D11Renderer inicializado com sucesso");
    return true;
}

void PreviewWidget::render_frame(const capture::FramePtr& frame) {
    if (!renderer_initialized_) {
        if (!initialize_renderer()) {
            return;
        }
    }
    
    if (!frame || !frame->is_valid()) {
        return;
    }
    
    auto result = renderer_->render(frame);
    if (result.isErr()) {
        LOG_ERROR("Falha ao renderizar frame: {}", result.error().message);
        return;
    }
    
    result = renderer_->present();
    if (result.isErr()) {
        LOG_ERROR("Falha ao apresentar frame: {}", result.error().message);
    }
}

bool PreviewWidget::is_renderer_ready() const {
    return renderer_initialized_;
}

void PreviewWidget::paintEvent(QPaintEvent* event) {
    // If the D3D11 renderer is active, do nothing here
    // D3D11 renders directly
    if (renderer_initialized_) {
        return;
    }
    
    // Otherwise, draw the placeholder
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Draw placeholder
    painter.setPen(QPen(QColor(100, 100, 100), 2));
    painter.setFont(QFont("Arial", 16));
    
    QRect textRect = rect();
    painter.drawText(textRect, Qt::AlignCenter,
                     "Selecione um dispositivo para iniciar a captura");
    
    // Draw border
    painter.drawRect(rect().adjusted(1, 1, -1, -1));
}

void PreviewWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    
    // Resizes the renderer if it is initialized
    if (renderer_initialized_ && renderer_) {
        auto result = renderer_->resize(event->size().width(), event->size().height());
        if (result.isErr()) {
            LOG_ERROR("Falha ao redimensionar renderizador: {}", result.error().message);
        }
    }
    
    update();
}

QPaintEngine* PreviewWidget::paintEngine() const {
    // Returns nullptr to indicate that we handle our own rendering
    // This prevents Qt from trying to render over D3D11
    return nullptr;
}

} // namespace captura
