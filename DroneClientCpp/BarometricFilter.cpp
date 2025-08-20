#include "BarometricFilter.h"
#include <cmath>

const float R = 8.314f;
const float M = 0.029f;
const float g = 9.80665f;

int futureWindow = 15;
std::vector<float> futureBarValues;
std::vector<float> PastBarValues(futureWindow, 0);
bool fl = true;
float calculateHeight(float bar, float temp)
{
	static double firstBar=0;
	if (fl && bar != 0)
	{
		firstBar = bar;
		fl = false;
	}
	
	return (R * (temp + 273) / (M * g)) * log(firstBar / bar);
}

float computeWeightWindowBar(std::vector<float> futureBar, std::vector<float> PastBar)
{
	float sumWeight = 0, computeValue = 0;
	for (int i = 1; i <= futureBar.size(); ++i) sumWeight += i;
	for (int i = 1; i <= PastBar.size(); ++i) sumWeight += i;

	for (int i = 0; i < futureBar.size(); ++i)
		computeValue += ((futureBar.size() - i) / sumWeight) * futureBar[i];

	for (int i = 0; i < PastBar.size(); ++i)
		computeValue += ((i + 1) / sumWeight) * PastBar[i];

	return computeValue;
}

float computeBarHeight(float currentBar, float temperature)
{
	float ClearBarHeight = calculateHeight(currentBar, temperature);

	if (futureBarValues.size() < futureWindow)
	{
		futureBarValues.push_back(ClearBarHeight);
		return 0.0f;
	}
	else
	{
		PastBarValues.erase(PastBarValues.begin());
		PastBarValues.push_back(futureBarValues.front());

		futureBarValues.erase(futureBarValues.begin());
		futureBarValues.push_back(ClearBarHeight);

		return computeWeightWindowBar(futureBarValues, PastBarValues);
	}
}
