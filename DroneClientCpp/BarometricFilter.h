#pragma once
#include <vector>

extern int futureWindow;
extern std::vector<float> futureBarValues;
extern std::vector<float> PastBarValues;

float calculateHeight(float bar, float temp);
float computeWeightWindowBar(std::vector<float> futureBar, std::vector<float> PastBar);
float computeBarHeight(float currentBar, float temperature);
