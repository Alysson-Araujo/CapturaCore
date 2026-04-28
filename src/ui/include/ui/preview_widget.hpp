#pragma once

#include <QWidget>
#include <memory>
#include "render/d3d11_renderer.hpp"
#include "pipeline/frame.hpp"

namespace captura {

class PreviewWidget : public QWidget {
    Q_OBJECT
    
public:
    explicit PreviewWidget(QWidget* parent = nullptr);
    ~PreviewWidget() override;
    
    // Initializes the D3D11 renderer
    bool initialize_renderer();
    
    // Renders a frame
    void render_frame(const capture::FramePtr& frame);
    
    // Checks whether the renderer is initialized
    [[nodiscard]] bool is_renderer_ready() const;
    
    // Gets a pointer to the renderer (for settings)
    [[nodiscard]] capture::D3D11Renderer* get_renderer() const { return renderer_.get(); }
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    QPaintEngine* paintEngine() const override;
    
private:
    std::unique_ptr<capture::D3D11Renderer> renderer_;
    bool renderer_initialized_{false};
};

} // namespace captura
