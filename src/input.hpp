#ifndef BLOCKHEADS_SRC_INPUT_HPP_
#define BLOCKHEADS_SRC_INPUT_HPP_

#include "camera.hpp"
#include "inventory.hpp"

#include <string>

struct GLFWwindow;

namespace blockheads {

class Input {
public:
    void Attach(GLFWwindow* window) noexcept;
    void Update(Camera& camera, float dt, bool block_scroll_zoom = false) noexcept;

    bool CursorNdc(float& out_ndc_x, float& out_ndc_y) const noexcept;
    bool CursorWindowPos(float& out_px,
                         float& out_py,
                         int& out_win_w,
                         int& out_win_h) const noexcept;
    bool ConsumeLeftClick(float& out_px,
                          float& out_py,
                          float& out_ndc_x,
                          float& out_ndc_y,
                          int& out_win_w,
                          int& out_win_h) noexcept;
    bool ConsumeRightClick(float& out_px,
                           float& out_py,
                           float& out_ndc_x,
                           float& out_ndc_y,
                           int& out_win_w,
                           int& out_win_h) noexcept;
    bool ConsumeEscapeRequest() noexcept;
    void RequestCloseWindow() noexcept;
    bool ConsumeRecenterRequest() noexcept;
    bool ConsumeFollowToggle() noexcept;
    bool ConsumeClearQueue() noexcept;
    bool ConsumeDayNightToggle() noexcept;
    bool ConsumeProfileToggle() noexcept;
    bool ConsumeInventoryToggle() noexcept;
    bool ConsumeHelpToggle() noexcept;
    bool ConsumeCameraModeToggle() noexcept;
    bool ConsumeSaveRequest() noexcept;
    bool ConsumeLoadRequest() noexcept;
    bool ConsumeBasketSubCycle() noexcept;
    int ConsumePaintCycleDelta() noexcept;
    bool ConsumeNextWorkerRequest() noexcept;
    bool ConsumeEatRequest() noexcept;
    bool ConsumeMeditateRequest() noexcept;
    bool ConsumeSleepToggle() noexcept;
    bool IsTimeFastForwardHeld() const noexcept;
    bool ConsumeHotbarSlot(int& out_slot) noexcept;
    bool DidManualPan() const noexcept;

    void SetTextCaptureEnabled(bool enabled) noexcept;
    bool ConsumeTypedText(std::string& out_chars,
                          bool& out_backspace,
                          bool& out_enter);

private:
    static void ScrollCallback(GLFWwindow* window,
                               double x_offset,
                               double y_offset) noexcept;
    static void CharCallback(GLFWwindow* window, unsigned int codepoint) noexcept;

    bool WindowPixelToNdc(double px,
                          double py,
                          float& out_ndc_x,
                          float& out_ndc_y) const noexcept;

    GLFWwindow* window_ = nullptr;
    double pending_scroll_y_ = 0.0;

    bool left_was_down_ = false;
    bool left_dragging_ = false;
    double left_press_x_ = 0.0;
    double left_press_y_ = 0.0;
    bool right_was_down_ = false;
    bool right_dragging_ = false;
    double right_press_x_ = 0.0;
    double right_press_y_ = 0.0;
    bool alt_dragging_ = false;
    double last_cursor_x_ = 0.0;
    double last_cursor_y_ = 0.0;

    bool pending_left_click_ = false;
    double click_x_ = 0.0;
    double click_y_ = 0.0;
    bool pending_right_click_ = false;
    double right_click_x_ = 0.0;
    double right_click_y_ = 0.0;

    bool escape_key_was_down_ = false;
    bool escape_requested_ = false;
    bool recenter_key_was_down_ = false;
    bool recenter_requested_ = false;
    bool follow_key_was_down_ = false;
    bool follow_toggle_requested_ = false;
    bool clear_key_was_down_ = false;
    bool clear_queue_requested_ = false;
    bool day_night_key_was_down_ = false;
    bool day_night_toggle_requested_ = false;
    bool profile_key_was_down_ = false;
    bool profile_toggle_requested_ = false;
    bool inventory_key_was_down_ = false;
    bool inventory_toggle_requested_ = false;
    bool help_key_was_down_ = false;
    bool help_toggle_requested_ = false;
    bool camera_mode_was_down_ = false;
    bool camera_mode_requested_ = false;
    bool save_was_down_ = false;
    bool save_requested_ = false;
    bool load_was_down_ = false;
    bool load_requested_ = false;
    bool basket_cycle_key_was_down_ = false;
    bool basket_cycle_requested_ = false;
    bool paint_prev_was_down_ = false;
    bool paint_next_was_down_ = false;
    int paint_cycle_delta_ = 0;
    bool next_worker_was_down_ = false;
    bool next_worker_requested_ = false;
    bool eat_key_was_down_ = false;
    bool eat_requested_ = false;
    bool meditate_key_was_down_ = false;
    bool meditate_requested_ = false;
    bool sleep_key_was_down_ = false;
    bool sleep_toggle_requested_ = false;
    bool time_fast_forward_held_ = false;

    bool hotbar_slot_pending_ = false;
    int selected_hotbar_slot_ = 0;
    bool did_manual_pan_ = false;

    bool text_capture_enabled_ = false;
    std::string typed_chars_;
    bool text_backspace_was_down_ = false;
    bool text_backspace_requested_ = false;
    bool text_enter_was_down_ = false;
    bool text_enter_requested_ = false;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_INPUT_HPP_
