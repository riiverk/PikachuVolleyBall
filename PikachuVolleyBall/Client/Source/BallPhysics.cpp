#include "BallPhysics.h"
#include "GameState.h"
#include <mmsystem.h>
#include <iostream>
#include <cmath>

using namespace std;

void BallMove_1() {
	const int left = GameConst::CourtLeft, right = GameConst::CourtRight;
	const float gravity = GameConst::BallGravity;
	const float p_Force = GameConst::HitForce;
	const float s_Force = GameConst::SpikeForce;
	static float spike_vx = 0, spike_vy = 0;
	static bool hit_top = false;
	bool hit_p1 = false, hit_p2 = false, hit_net = false;
	RECT p1_rect = { p1.x + GameConst::PlayerHeadLeft, p1.y, p1.x + GameConst::PlayerHeadRight, p1.y + GameConst::PlayerHeadHeight };
	RECT p2_rect = { p2.x + GameConst::PlayerHeadLeft, p2.y, p2.x + GameConst::PlayerHeadRight, p2.y + GameConst::PlayerHeadHeight };
	RECT ball_rect = { (int)ball.x, (int)ball.y, (int)ball.x + GameConst::BallSize, (int)ball.y + GameConst::BallSize };
	RECT net_rect = { GameConst::NetLeft, GameConst::NetTop, GameConst::NetRight, GameConst::CourtBottom };

	if (ball_rect.top <= GameConst::CeilingY) {
		if (!hit_top) {
			ball.y = GameConst::CeilingY;
			ball.vy = abs(ball.vy);
			hit_top = true;
		}
	}
	else if (ball.y > 0)
		hit_top = false;

	ball.vy += gravity * tick;
	ball.x += ball.vx * tick * GameConst::BallTimeScale;
	ball.y += ball.vy * tick * GameConst::BallTimeScale;

	ball_rect.left = (int)ball.x + GameConst::BallCollisionInset;
	ball_rect.top = (int)ball.y + GameConst::BallCollisionInset;
	ball_rect.right = (int)ball.x + GameConst::BallCollisionSize;
	ball_rect.bottom = (int)ball.y + GameConst::BallCollisionSize;

	if (ball.y >= GameConst::BallFloorY) {
		smaller = 0;
		ball.y = GameConst::BallFloorY;
		ball.vy = -ball.vy * GameConst::BallFloorRestitution;
		if (ball.x < GameConst::NetLeft) {
			++p2.score;
			PlaySound(TEXT("Resources\\sounds\\WAVE146_1.wav"), NULL, SND_SYNC);
			gameset_2 = true;
			cnt = 0;
		}
		else if (ball.x > GameConst::NetRight) {
			++p1.score;
			PlaySound(TEXT("Resources\\sounds\\WAVE146_1.wav"), NULL, SND_SYNC);
			gameset_1 = true;
			cnt = 0;
		}
		if (spike) {
			ball.vy = prev_vy;
			ball.vx = prev_vx;
			spike = false;
		}
	}

	if (ball.x <= left) {
		ball.x = left;
		ball.vx = -ball.vx * GameConst::BallWallRestitution;
	}
	else if (ball.x + GameConst::BallCollisionSize >= right) {
		ball.x = right - GameConst::BallCollisionSize;
		ball.vx = -ball.vx * GameConst::BallWallRestitution;
	}

	if (ball_rect.right > net_rect.left && ball_rect.left < net_rect.right &&
		ball_rect.bottom > net_rect.top && ball_rect.top < net_rect.bottom) {
		if (ball.x < GameConst::NetLeft)
			ball.x = GameConst::NetLeft - GameConst::BallCollisionSize;
		else
			ball.x = GameConst::NetRight - GameConst::BallCollisionInset;
		ball.vy = abs(ball.vy) * GameConst::BallNetVerticalRestitution;
		ball.vx = -ball.vx * GameConst::BallNetHorizontalRestitution;
		hit_net = true;
	}
	else
		hit_net = false;

	if (ball_rect.right > p1_rect.left && ball_rect.left < p1_rect.right &&
		ball_rect.bottom > p1.y && ball_rect.top < p1.y + GameConst::PlayerHeadHeight) {
		hit_p1 = true;
		ball.y = p1.y - GameConst::BallCollisionSize;
		if (spike) {
			ball.vy = prev_vy;
			ball.vx = prev_vx;
			spike = false;
		}
		if (isZ) {
			spike = true;
			if (ball.x < GameConst::NetLeft)
				ball.vx = s_Force * GameConst::BallHitHorizontalRatio;
			else
				ball.vx = -s_Force * GameConst::BallHitHorizontalRatio;
		}
		else {
			if (ball.x < GameConst::NetLeft)
				ball.vx = p_Force * GameConst::BallHitHorizontalRatio;
			else
				ball.vx = -p_Force * GameConst::BallHitHorizontalRatio;
		}
		if (spike)
			ball.vy = GameConst::BallSpikeVelocityY;
		else
			ball.vy = GameConst::BallHitVelocityY;
		float center = p1.x + GameConst::PlayerCenterX;
		ball.vx += (ball.x + GameConst::BallCenterX - center) * GameConst::BallHitOffsetScale;
	}

	if (ball_rect.right > p2_rect.left && ball_rect.left < p2_rect.right &&
		ball_rect.bottom > p2.y && ball_rect.top < p2.y + GameConst::PlayerHeadHeight) {
		hit_p2 = true;
		ball.y = p2.y - GameConst::BallCollisionSize;
		if (spike) {
			ball.vy = prev_vy;
			ball.vx = prev_vx;
			spike = false;
		}
		if (isEnter) {
			spike = true;
			if (ball.x < GameConst::NetLeft)
				ball.vx = s_Force * GameConst::BallHitHorizontalRatio;
			else
				ball.vx = -s_Force * GameConst::BallHitHorizontalRatio;
		}
		else {
			if (ball.x < GameConst::NetLeft)
				ball.vx = p_Force * GameConst::BallHitHorizontalRatio;
			else
				ball.vx = -p_Force * GameConst::BallHitHorizontalRatio;
		}
		if (spike)
			ball.vy = GameConst::BallSpikeVelocityY;
		else
			ball.vy = GameConst::BallHitVelocityY;
		float center = p2.x + GameConst::PlayerCenterX;
		ball.vx += (ball.x + GameConst::BallCenterX - center) * GameConst::BallHitOffsetScale;
	}
}

void BallMove_2() {
	const int left = GameConst::CourtLeft, right = GameConst::CourtRight;
	const float gravity = GameConst::BallGravity;
	const float p_Force = GameConst::HitForce;
	const float s_Force = GameConst::SpikeForce;
	static float spike_vx = 0, spike_vy = 0;
	static bool hit_top = false;
	bool hit_p1 = false, hit_p2 = false, hit_net = false;
	RECT p1_rect = { p1.x + GameConst::PlayerHeadLeft, p1.y, p1.x + GameConst::PlayerHeadRight, p1.y + GameConst::PlayerHeadHeight };
	RECT p2_rect = { p2.x + GameConst::PlayerHeadLeft, p2.y, p2.x + GameConst::PlayerHeadRight, p2.y + GameConst::PlayerHeadHeight };
	RECT ball_rect = { (int)ball.x, (int)ball.y, (int)ball.x + GameConst::BallSize, (int)ball.y + GameConst::BallSize };
	RECT net_rect = { GameConst::NetLeft, GameConst::NetTop, GameConst::NetRight, GameConst::CourtBottom };

	if (ball_rect.top <= GameConst::CeilingY) {
		if (!hit_top) {
			ball.y = GameConst::CeilingY;
			ball.vy = abs(ball.vy);
			hit_top = true;
		}
	}
	else if (ball.y > 0)
		hit_top = false;

	ball.vy += gravity * tick;
	ball.x += ball.vx * tick * GameConst::BallTimeScale;
	ball.y += ball.vy * tick * GameConst::BallTimeScale;

	ball_rect.left = (int)ball.x + GameConst::BallCollisionInset;
	ball_rect.top = (int)ball.y + GameConst::BallCollisionInset;
	ball_rect.right = (int)ball.x + GameConst::BallCollisionSize;
	ball_rect.bottom = (int)ball.y + GameConst::BallCollisionSize;

	if (ball.y >= GameConst::BallFloorY) {
		smaller = 0;
		ball.y = GameConst::BallFloorY;
		ball.vy = -ball.vy * GameConst::BallFloorRestitution;
		if (ball.x < GameConst::NetLeft) {
			++p2.score;
			PlaySound(TEXT("Resources\\sounds\\WAVE146_1.wav"), NULL, SND_SYNC);
			gameset_2 = true;
			cnt = 0;
		}
		else if (ball.x > GameConst::NetRight) {
			++p1.score;
			PlaySound(TEXT("Resources\\sounds\\WAVE146_1.wav"), NULL, SND_SYNC);
			gameset_1 = true;
			cnt = 0;
		}
		if (spike) {
			ball.vy = prev_vy;
			ball.vx = prev_vx;
			spike = false;
		}
	}

	if (ball.x <= left) {
		ball.x = left;
		ball.vx = -ball.vx * GameConst::BallWallRestitution;
	}
	else if (ball.x + GameConst::BallCollisionSize >= right) {
		ball.x = right - GameConst::BallCollisionSize;
		ball.vx = -ball.vx * GameConst::BallWallRestitution;
	}

	if (ball_rect.right > net_rect.left && ball_rect.left < net_rect.right &&
		ball_rect.bottom > net_rect.top && ball_rect.top < net_rect.bottom) {
		if (ball.x < GameConst::NetLeft)
			ball.x = GameConst::NetLeft - GameConst::BallCollisionSize;
		else
			ball.x = GameConst::NetRight - GameConst::BallCollisionInset;
		ball.vy = abs(ball.vy) * GameConst::BallNetVerticalRestitution;
		ball.vx = -ball.vx * GameConst::BallNetHorizontalRestitution;
		hit_net = true;
	}
	else
		hit_net = false;

	if (ball_rect.right > p1_rect.left && ball_rect.left < p1_rect.right &&
		ball_rect.bottom > p1.y && ball_rect.top < p1.y + GameConst::PlayerHeadHeight) {
		hit_p1 = true;
		float center = p1.x + GameConst::PlayerCenterX;
		ball.y = p1.y - GameConst::BallCollisionSize;
		if (!p1.evil) {
			if (spike) {
				ball.vy = prev_vy;
				ball.vx = prev_vx;
				spike = false;
			}
			if (isZ) {
				spike = true;
				if (ball.x < GameConst::NetLeft)
					ball.vx = s_Force * GameConst::BallHitHorizontalRatio;
				else
					ball.vx = -s_Force * GameConst::BallHitHorizontalRatio;
			}
			else {
				if (ball.x < GameConst::NetLeft)
					ball.vx = p_Force * GameConst::BallHitHorizontalRatio;
				else
					ball.vx = -p_Force * GameConst::BallHitHorizontalRatio;
			}
			if (spike)
				ball.vy = GameConst::BallSpikeVelocityY;
			else
				ball.vy = GameConst::BallHitVelocityY;
			ball.vx += (ball.x + GameConst::BallCenterX - center) * GameConst::BallHitOffsetScale;
		}
		else {
			if (ball_rect.right > p1_rect.left && ball_rect.left < p1_rect.right &&
				ball_rect.bottom > p1.y && ball_rect.top < p1.y + GameConst::PlayerHeadHeight) {
				hit_p1 = true;
				ball.y = p1.y - GameConst::BallCollisionSize;
				if (spike) {
					ball.vy = prev_vy;
					ball.vx = prev_vx;
					spike = false;
				}
				if (isZ) {
					spike = true;
					if (ball.x < GameConst::NetLeft)
						ball.vx = s_Force * GameConst::AwakenedBallSpikeHorizontalRatio;
					else
						ball.vx = -s_Force * GameConst::AwakenedBallSpikeHorizontalRatio;
				}
				else {
					if (ball.x < GameConst::NetLeft)
						ball.vx = p_Force * GameConst::AwakenedBallHitHorizontalRatio;
					else
						ball.vx = -p_Force * GameConst::AwakenedBallHitHorizontalRatio;
				}
				if (spike)
					ball.vy = GameConst::AwakenedBallSpikeVelocityY;
				else
					ball.vy = GameConst::AwakenedBallHitVelocityY;
				ball.vx += (ball.x + GameConst::BallCenterX - center) * GameConst::AwakenedBallHitOffsetScale;
			}
		}
	}

	if (ball_rect.right > p2_rect.left && ball_rect.left < p2_rect.right &&
		ball_rect.bottom > p2.y && ball_rect.top < p2.y + GameConst::PlayerHeadHeight) {
		hit_p2 = true;
		ball.y = p2.y - GameConst::BallCollisionSize;
		float center = p2.x + GameConst::PlayerCenterX;
		if (!p2.evil) {
			if (spike) {
				ball.vy = prev_vy;
				ball.vx = prev_vx;
				spike = false;
			}
			if (isEnter) {
				spike = true;
				if (ball.x < GameConst::NetLeft)
					ball.vx = s_Force * GameConst::BallHitHorizontalRatio;
				else
					ball.vx = -s_Force * GameConst::BallHitHorizontalRatio;
			}
			else {
				if (ball.x < GameConst::NetLeft)
					ball.vx = p_Force * GameConst::BallHitHorizontalRatio;
				else
					ball.vx = -p_Force * GameConst::BallHitHorizontalRatio;
			}
			if (spike)
				ball.vy = GameConst::BallSpikeVelocityY;
			else
				ball.vy = GameConst::BallHitVelocityY;
			float center = p2.x + GameConst::PlayerCenterX;
			ball.vx += (ball.x + GameConst::BallCenterX - center) * GameConst::BallHitOffsetScale;
		}
		else {
			if (ball_rect.right > p2_rect.left && ball_rect.left < p2_rect.right &&
				ball_rect.bottom > p2.y && ball_rect.top < p2.y + GameConst::PlayerHeadHeight) {
				hit_p2 = true;
				ball.y = p2.y - GameConst::BallCollisionSize;
				if (spike) {
					ball.vy = prev_vy;
					ball.vx = prev_vx;
					spike = false;
				}
				if (isEnter) {
					spike = true;
					if (ball.x < GameConst::NetLeft)
						ball.vx = s_Force * GameConst::AwakenedBallSpikeHorizontalRatio;
					else
						ball.vx = -s_Force * GameConst::AwakenedBallSpikeHorizontalRatio;
				}
				else {
					if (ball.x < GameConst::NetLeft)
						ball.vx = p_Force * GameConst::AwakenedBallHitHorizontalRatio;
					else
						ball.vx = -p_Force * GameConst::AwakenedBallHitHorizontalRatio;
				}
				if (spike)
					ball.vy = GameConst::AwakenedBallSpikeVelocityY;
				else
					ball.vy = GameConst::AwakenedBallHitVelocityY;
				float center = p2.x + GameConst::PlayerCenterX;
				ball.vx += (ball.x + GameConst::BallCenterX - center) * GameConst::AwakenedBallHitOffsetScale;
			}
		}
	}
}

void Afterimages(float ball_x, float ball_y, float ball_vx, float ball_vy, Ball afterimage[]) {
	float vec = sqrt(ball_vx * ball_vx + ball_vy * ball_vy);

	if (vec < 0.0001f) {
		afterimage[0].x = ball_x;
		afterimage[0].y = ball_y;
		afterimage[1].x = ball_x;
		afterimage[1].y = ball_y;
		return;
	}

	float vec_vx = ball_vx / vec;
	float vec_vy = ball_vy / vec;
	const float distance = GameConst::SpikeTrailSpacing;

	afterimage[0].x = ball_x - vec_vx * distance;
	afterimage[0].y = ball_y - vec_vy * distance;

	afterimage[1].x = ball_x - vec_vx * distance * 2.0f;
	afterimage[1].y = ball_y - vec_vy * distance * 2.0f;

}
