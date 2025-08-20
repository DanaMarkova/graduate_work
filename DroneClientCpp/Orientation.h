#pragma once

struct Vec3 { float x, y, z; };

struct ORI
{
	float sinX, sinY, cosZ; // Earth's plane tilt
	float Pitch, Roll, Yaw; // Sovereign orientation (not Euler)
	float IneX, IneY, IneZ; // Inertial accelerations
};

ORI WorkAccGyroMag(const Vec3 acc, const Vec3 gyr, const Vec3 mag, const float mag_shift, const float alpha, float period);
ORI addGyro(Vec3 gyr, float period);
ORI addAcc(const Vec3 acc, const float alpha, float period);
ORI addMag(const Vec3 mag, const float mag_shift, const float alpha, float period);
Vec3 RotateToZ(const Vec3 vec, bool Rev = false);
void cleanOrientation();
