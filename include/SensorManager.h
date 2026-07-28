#ifndef SENSORMANAGER_H
#define SENSORMANAGER_H

#include <Arduino.h>
#include <DHT.h>
#include "RobotConfig.h"

enum class UltrasonicResultState {
  DistanceValid,
  ClearNoEcho,
  SensorFault
};

struct SensorSnapshot {
  float distanceCm = -1.0f;
  bool distanceValid = false;
  bool distanceFacingFront = true;
  UltrasonicResultState ultrasonicState = UltrasonicResultState::ClearNoEcho;
  unsigned long distanceSampleSequence = 0;
  float temperature = NAN;
  bool temperatureValid = false;
  float humidity = NAN;
  bool humidityValid = false;
  int gasRaw = 0;
  int gasFiltered = 0;
  bool mq2Warmup = true;
  bool irObstacleDetected = false;
  bool flameDetected = false;
  unsigned long updatedMs = 0;
};

class SensorManager {
public:
  SensorManager();

  void begin();
  void update();
  void setDistanceFacingFront(bool facingFront);
  unsigned long requestDistanceSample(bool facingFront);
  bool isDistanceSampleInProgress() const;
  unsigned long distanceSampleSequence() const;
  float forceDistanceSample();
  const SensorSnapshot& snapshot() const;
  float readDistanceCm();
  float readTemperature();
  float readHumidity();
  int readGasRaw();
  int readGasFiltered() const;
  bool isMq2WarmingUp() const;

private:
  DHT dht;
  SensorSnapshot current;
  unsigned long startupMs;
  unsigned long lastFastSensorMs;
  unsigned long lastUltrasonicMs;
  unsigned long lastDhtMs;
  bool nextDistanceFacingFront;
  int mq2Samples[RobotConfig::MQ2_FILTER_SAMPLES];
  int mq2SampleCount;
  int mq2SampleIndex;
  long mq2SampleSum;
  enum class UltrasonicState {
    Idle,
    TriggerLow,
    TriggerHigh,
    WaitingEcho
  };
  UltrasonicState ultrasonicState;
  bool activeDistanceFacingFront;
  unsigned long ultrasonicStateStartedUs;
  unsigned long distanceSampleSequenceCounter;
  int ultrasonicFaultEvidenceCount;
  bool echoHighAtSampleStart;
  volatile bool echoRiseCaptured;
  volatile bool echoFallCaptured;
  volatile unsigned long echoRiseUs;
  volatile unsigned long echoFallUs;
  static SensorManager* activeInstance;

  void updateFastSensors(unsigned long now);
  void updateUltrasonic(unsigned long nowMs, unsigned long nowUs);
  void updateDht(unsigned long now);
  void startDistanceSample(unsigned long nowUs, bool facingFront);
  void advanceDistanceSample(unsigned long nowUs);
  void finishDistanceSample(float distanceCm, bool valid, UltrasonicResultState resultState);
  void finishAbnormalDistanceSample();
  void pushMq2Sample(int raw);
  bool readActiveDigital(int pin, int activeLevel) const;
  static void IRAM_ATTR handleEchoInterrupt();
  void IRAM_ATTR onEchoInterrupt();
};

#endif // SENSORMANAGER_H
