"""Web page that shows the real pendulum next to its digital twin.

It only watches. It never talks to the encoder, the ODrive or the controller.

Usage: venv/bin/python apps/dashboard/server.py [--host 0.0.0.0] [--port 8080]

Anyone on the same network can open the page. Use --host 127.0.0.1 to prevent that.
"""

import argparse
import asyncio
import contextlib
import fcntl
import os
import struct
import threading
import time
from pathlib import Path

import cv2
import uvicorn
from starlette.applications import Starlette
from starlette.responses import FileResponse, JSONResponse, StreamingResponse
from starlette.routing import Route

# Logitech C920, by serial number. For another camera, see /dev/v4l/by-id/.
CAMERA = "/dev/v4l/by-id/usb-046d_HD_Pro_Webcam_C920_299536AF-video-index0"
PAGE = Path(__file__).parent / "index.html"

# Camera settings that OpenCV does not offer, from linux/v4l2-controls.h
VIDIOC_S_CTRL = 0xC008561C
DYNAMIC_FRAMERATE = 0x009A0903  # 1 lets the camera slow down in low light
LIGHT_FREQUENCY = 0x00980918  # 1 is 50 Hz mains, 2 is 60 Hz; avoids flicker
AUTOFOCUS = 0x009A090C  # 1 may refocus when the pendulum swings past
FOCUS = 0x009A090A  # 0 is far away, 250 is very close

CAMERA_CONTROLS = (
    (DYNAMIC_FRAMERATE, 0),
    (LIGHT_FREQUENCY, 1),
    (AUTOFOCUS, 0),  # must be off before the focus can be set
    (FOCUS, 0),
)


def set_camera_control(path, control, value):
    with open(path, "rb+", buffering=0) as device:
        fcntl.ioctl(device, VIDIOC_S_CTRL, struct.pack("Ii", control, value))


class Camera:
    """Reads the camera in a background thread and keeps only the newest image.

    The camera compresses each image to JPEG itself, so we pass it on unchanged.
    """

    def __init__(self, path, width=1280, height=720, fps=30):
        self.path, self.width, self.height, self.target_fps = path, width, height, fps
        self.jpeg, self.number, self.received = None, 0, 0.0
        self.fps = 0.0
        self._new_image = threading.Condition()
        self._stop = threading.Event()
        self._thread = threading.Thread(target=self._run)

    def start(self):
        self._thread.start()

    def stop(self):
        self._stop.set()
        self._thread.join()

    def connected(self):
        return self.jpeg is not None and time.monotonic() - self.received < 1.0

    def problem(self):
        """Say why there is no picture, or return None if there is one."""
        if self.connected():
            return None
        if not Path(self.path).exists():
            return "Camera not found. Is it plugged in?"
        if not os.access(self.path, os.R_OK | os.W_OK):
            return "No permission. Run scripts/setup-linux.sh"
        return "Waiting for the camera"

    def wait_for_image(self, after, timeout=1.0):
        """Return (number, jpeg) for an image newer than `after`, or None if none arrives."""
        with self._new_image:
            if self._new_image.wait_for(lambda: self.number > after, timeout):
                return self.number, self.jpeg
            return None

    def _open(self):
        for control, value in CAMERA_CONTROLS:
            with contextlib.suppress(OSError):  # not every camera has these
                set_camera_control(self.path, control, value)

        # OpenCV needs the number N in /dev/videoN, which can change on every replug.
        number = int(Path(self.path).resolve().name.removeprefix("video"))
        video = cv2.VideoCapture(number, cv2.CAP_V4L2)
        video.set(cv2.CAP_PROP_FOURCC, cv2.VideoWriter_fourcc(*"MJPG"))
        video.set(cv2.CAP_PROP_FRAME_WIDTH, self.width)
        video.set(cv2.CAP_PROP_FRAME_HEIGHT, self.height)
        video.set(cv2.CAP_PROP_FPS, self.target_fps)
        # With one buffer, the camera loses every second image while we read the first.
        # More than two would only queue up old images.
        video.set(cv2.CAP_PROP_BUFFERSIZE, 2)
        video.set(cv2.CAP_PROP_CONVERT_RGB, 0)  # keep the camera's JPEG
        return video

    def _run(self):
        while not self._stop.is_set():
            video = self._open() if os.access(self.path, os.R_OK | os.W_OK) else None
            while video and not self._stop.is_set():
                ok, data = video.read()
                if not ok:
                    break
                now = time.monotonic()
                with self._new_image:
                    gap = now - self.received
                    self.fps = 0.9 * self.fps + 0.1 / gap if gap < 1.0 else 0.0
                    self.jpeg, self.received = data.tobytes(), now
                    self.number += 1
                    self._new_image.notify_all()
            if video:
                video.release()
            self._stop.wait(1.0)  # unplugged or not ready: try again


camera = Camera(CAMERA)


async def page(request):
    return FileResponse(PAGE)


async def camera_stream(request):
    async def images():
        number = 0
        while True:
            image = await asyncio.to_thread(camera.wait_for_image, number)
            if image:
                number, jpeg = image
                yield b"--image\r\nContent-Type: image/jpeg\r\nContent-Length: %d\r\n\r\n" % len(jpeg)
                yield jpeg + b"\r\n"

    return StreamingResponse(
        images(),
        media_type="multipart/x-mixed-replace; boundary=image",
        headers={"Cache-Control": "no-store"},
    )


async def status(request):
    return JSONResponse({"camera": {"problem": camera.problem(), "fps": round(camera.fps, 1)}})


@contextlib.asynccontextmanager
async def lifespan(app):
    camera.start()
    try:
        yield
    finally:
        camera.stop()


app = Starlette(
    routes=[
        Route("/", page),
        Route("/camera", camera_stream),
        Route("/status", status),
    ],
    lifespan=lifespan,
)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Show the pendulum camera and digital twin.")
    parser.add_argument("--host", default="0.0.0.0", help="127.0.0.1 allows only this PC")
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    uvicorn.run(app, host=args.host, port=args.port, log_level="warning",
                timeout_graceful_shutdown=1)
