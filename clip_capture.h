#pragma once

#include <opencv2/opencv.hpp>
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <deque>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "WindowHandler/WindowHandler.h"

namespace ClipCapture {

struct TimestampedFrame {
    std::chrono::steady_clock::time_point timestamp;
    cv::Mat frame;
};

inline std::deque<TimestampedFrame> frameBuffer;
inline std::mutex frameBufferMutex;
inline std::atomic<bool> captureRunning{false};
inline std::atomic<HWND> captureWindow{nullptr};
inline std::thread captureThread;

inline const std::chrono::seconds bufferDuration{60};
inline const std::chrono::milliseconds captureInterval{100};

inline void CaptureThreadLoop() {
    while (captureRunning.load()) {
        const auto start = std::chrono::steady_clock::now();
        const HWND hwnd = captureWindow.load();

        cv::Mat frame;
        if (hwnd && IsWindow(hwnd)) {
            WindowHandler::GetWindow(hwnd, frame);
        }
        if (!frame.empty()) {
            frame = frame.clone();
        }

        const auto timestamp = std::chrono::steady_clock::now();
        {
            std::lock_guard<std::mutex> lock(frameBufferMutex);
            if (!frame.empty()) {
                frameBuffer.push_back({timestamp, frame});
            }

            const auto cutoff = timestamp - bufferDuration;
            while (!frameBuffer.empty() && frameBuffer.front().timestamp < cutoff) {
                frameBuffer.pop_front();
            }
        }

        std::this_thread::sleep_until(start + captureInterval);
    }
}

inline void StartCaptureThread(HWND hwnd) {
    if (captureRunning.exchange(true)) {
        return;
    }

    captureWindow.store(hwnd);
    captureThread = std::thread(CaptureThreadLoop);
}

inline void UpdateCaptureWindow(HWND hwnd) {
    captureWindow.store(hwnd);
}

inline void StopCaptureThread() {
    captureRunning.store(false);
    if (captureThread.joinable()) {
        captureThread.join();
    }
}

inline void CaptureLastNSeconds(const std::string& filename) {
    const std::filesystem::path path(filename);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }

    std::vector<TimestampedFrame> snapshot;
    {
        std::lock_guard<std::mutex> lock(frameBufferMutex);
        snapshot.assign(frameBuffer.begin(), frameBuffer.end());
    }

    if (snapshot.size() < 2) {
        std::cerr << "CaptureLastNSeconds: not enough frames buffered yet ("
                  << snapshot.size() << "), skipping " << filename << std::endl;
        return;
    }

    const double realDuration = std::chrono::duration<double>(
        snapshot.back().timestamp - snapshot.front().timestamp).count();
    const double fps = realDuration > 0.0 ? snapshot.size() / realDuration : 10.0;

    const cv::Size frameSize = snapshot.front().frame.size();
    cv::VideoWriter writer(filename, cv::VideoWriter::fourcc('m', 'p', '4', 'v'),
                           fps, frameSize);
    if (!writer.isOpened()) {
        std::cerr << "CaptureLastNSeconds: failed to open writer for "
                  << filename << std::endl;
        return;
    }

    cv::Mat bgrFrame;
    for (const auto& timestampedFrame : snapshot) {
        if (timestampedFrame.frame.channels() == 4) {
            cv::cvtColor(timestampedFrame.frame, bgrFrame, cv::COLOR_BGRA2BGR);
            writer.write(bgrFrame);
        } else {
            writer.write(timestampedFrame.frame);
        }
    }
    writer.release();

    std::cout << "Saved clip: " << filename << " (" << snapshot.size()
              << " frames, ~" << fps << " fps, spans " << realDuration
              << "s)" << std::endl;
}

inline void RotateClips(const std::string& folder, size_t maxClips) {
    if (!std::filesystem::exists(folder)) {
        return;
    }

    std::vector<std::filesystem::directory_entry> clips;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() == ".mp4") {
            clips.push_back(entry);
        }
    }
    std::sort(clips.begin(), clips.end(), [](const auto& a, const auto& b) {
        return std::filesystem::last_write_time(a) <
               std::filesystem::last_write_time(b);
    });
    while (clips.size() > maxClips) {
        std::filesystem::remove(clips.front().path());
        clips.erase(clips.begin());
    }
}

} // namespace ClipCapture
