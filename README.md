# Smart IoT-based System for COVID-19 Indoor Safety Monitoring

Graduation project, B.Sc. in Computer Engineering, Birzeit University (June 2021).

**Team:** Mohammad Ghabin, Haneen Sa'adeh, Amal Ali
**Supervisor:** Dr. Nofal Nofal

A two-stage check at a building entrance, built to help reopen the Birzeit campus during COVID-19:

1. **Temperature check:** a NodeMCU (ESP8266) reads a contactless MLX90614-DCI infrared sensor, shows the reading on an I2C LCD, lights a red or green LED and pushes the reading to a Blynk mobile app. A high temperature sends a push notification to the guard.
2. **Mask check:** a YOLOv5 model trained on our own merged dataset detects `Mask` and `NoMask` faces from a camera feed.

![Wiring: NodeMCU ESP8266, MLX90614-DCI sensor, 16x2 I2C LCD and status LEDs](media/screenshots/wiring-esp8266-mlx90614-lcd.png)

## Demo

[media/demo.mp4](media/demo.mp4): the final project demo video, compressed to 720p.

## Results

| Metric (final epoch, test split) | Value |
|---|---|
| Precision | 0.969 |
| Recall | 0.941 |
| mAP@0.5 | **0.970** |
| mAP@0.5:0.95 | 0.676 |

Training: 1,000 epochs from scratch in three runs (300 + 300 + 400), each continuing from the previous run's best weights, on Google Colab, about 20 hours in total, batch size 96, image size 416. The charts, metrics and sample predictions in [`mask-detection/results/`](mask-detection/results/) are from the final 400-epoch run, so they start at an already-trained model.

![Training results](mask-detection/results/results.png)

![Live detection on a laptop webcam](media/screenshots/laptop-webcam-detection.png)

## How it works

### Stage 1: temperature (`firmware/`)

[`esp8266_mlx90614_blynk.ino`](firmware/esp8266_mlx90614_blynk/esp8266_mlx90614_blynk.ino)

- Takes 10 readings and averages them. If any reading differs from the latest by more than 2 °C, the batch is discarded and the LCD shows "Move Closer".
- Corrects each reading for supply-voltage drift (read on `A0`).
- Above 37.5 °C: shows "High Temperature!", red LED, Blynk notification.
- Below 30 °C or above 42 °C: treated as "no person in front of the sensor".
- Otherwise: shows ambient and body temperature and lights the green LED.
- Sends ambient and object temperature to Blynk virtual pins `V1`/`V2`, with LED widgets on `V3`/`V4`. Blynk also emailed a daily temperature report.

### Stage 2: mask detection (`mask-detection/`)

- **Data:** 6,151 images selected from WIDER FACE (2,988), MAFA (2,449), YOLO Medical Mask (601) and a few web images.
- **Labelling:** labelled in Roboflow, giving 10,767 annotations in two classes: `Mask` (5,355) and `NoMask` (5,412). Faces with incorrectly worn masks count as `NoMask`, because there wasn't enough data for a third class.
- **Pre-processing and augmentation:** resized to 416×416. Augmented with flip, 15–25% crop, ±30° rotation, ±20° shear, saturation, exposure, blur and noise, giving 14,759 images in a 70 / 10 / 20 train / validation / test split.
- **Model:** YOLOv5, trained from scratch. The config is [`models/custom_yolov5l.yaml`](mask-detection/models/custom_yolov5l.yaml), but its depth and width multipliers (0.33 / 0.50) are the YOLOv5s size, which is why the weights are about 14 MB.
- **Notebook:** [`Final_YOLOv5.ipynb`](mask-detection/Final_YOLOv5.ipynb) is adapted from Roboflow's "How to Train YOLOv5 on Custom Objects" tutorial. It covers Colab setup, dataset download, model config, training and evaluation. The outputs saved in it are from a short 5-epoch test run, not the full training. The Roboflow dataset key is redacted.
- **Weights:** [`weights/best.pt`](mask-detection/weights/best.pt), the best checkpoint from the 1,000-epoch run.

## Running the mask detector

```bash
git clone https://github.com/ultralytics/yolov5
cd yolov5
git checkout $(cat ../mask-detection/YOLOV5_COMMIT)   # the YOLOv5 version used in 2021
git apply ../mask-detection/detect.py.patch           # optional, see below
pip install -r requirements.txt
python detect.py --weights ../mask-detection/weights/best.pt --img 416 --conf 0.5 --source 0
```

`--source 0` uses the default webcam. The patch only adds `KMP_DUPLICATE_LIB_OK=True`, which was needed to run on macOS, plus a commented-out Blynk "No Mask Detected" notification that was never finished.

## Flashing the firmware

1. Install the ESP8266 board package and these libraries in the Arduino IDE: Adafruit MLX90614, Adafruit GFX, Blynk (legacy) and LiquidCrystal I2C.
2. Copy `firmware/esp8266_mlx90614_blynk/secrets.example.h` to `secrets.h` and fill in your Blynk token and Wi-Fi details. `secrets.h` is git-ignored.
3. Flash to a NodeMCU ESP-12E.

## What didn't get finished

These come straight from the project report.

- **Raspberry Pi:** the design ran the mask detector on a Raspberry Pi 3 Model B with the Pi Camera V2. Most libraries installed, but PyTorch could not be built on the Pi (the build failed and the Pi stopped responding), so the detector was demonstrated on a laptop webcam instead. ([screenshot](media/screenshots/raspberry-pi-pytorch-build-failure.png))
- **Mobile app:** the Blynk app only shows live temperature and the daily report. Mask alerts to the guard's phone were designed but not shipped.
- **Social distancing:** proposed as future work only. It would be a third stage using a CCTV camera.
- **Firmware edge case:** the 37.5 °C check runs before the 30–42 °C range check, so a reading above 42 °C is reported as "High Temperature" rather than "no person".

The work was done mostly remotely during the pandemic. Hardware arrived late, and annotating the dataset took the team a full week.

## Repository layout

```
firmware/esp8266_mlx90614_blynk/   NodeMCU sketch + secrets template
mask-detection/
  Final_YOLOv5.ipynb               Colab training notebook
  models/custom_yolov5l.yaml       model config (2 classes)
  weights/best.pt                  trained weights
  results/                         metrics, curves, confusion matrix, sample predictions
  detect.py.patch                  local changes to YOLOv5's detect.py
  YOLOV5_COMMIT                    the YOLOv5 commit used
media/                             demo video and screenshots
```

## Credits

- [Ultralytics YOLOv5](https://github.com/ultralytics/yolov5) (GPL-3.0). This repo does not include YOLOv5 itself, only the config, a patch and the trained weights.
- Datasets: [WIDER FACE](http://shuoyang1213.me/WIDERFACE/), [MAFA](https://www.kaggle.com/rahulmangalampalli/mafa-data) and [YOLO Medical Mask](https://www.kaggle.com/gooogr/yolo-medical-mask-dataset). The images are not redistributed here.
- Labelling and augmentation: [Roboflow](https://roboflow.com). The training notebook is based on Roboflow's YOLOv5 tutorial notebook.
