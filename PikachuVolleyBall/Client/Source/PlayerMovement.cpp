#include "PlayerMovement.h"
#include "GameState.h"

void moveJump()
{
	if (isR)
	{
		p1.y += velocityY_1;
		velocityY_1 += gravity;

		if (p1.y >= GameConst::PlayerGroundY)  // 바닥 도착
		{
			p1.y = GameConst::PlayerGroundY;
			isR = false;
			isZ = false;
			velocityY_1 = 0;
			p1.jumpCnt = 0;
		}
	}
	if (isUp)
	{
		p2.y += velocityY_2;
		velocityY_2 += gravity;

		if (p2.y >= GameConst::PlayerGroundY)  // 바닥 도착
		{
			p2.y = GameConst::PlayerGroundY;
			isUp = false;
			isEnter = false;
			velocityY_2 = 0;
			p2.jumpCnt = 0;
		}
	}
}

void moveSlide()
{
	if (isSlide_Left_1)
	{
		if (p1.slideCnt == 0)
		{
			p1.slideCnt = 0;
			isSlide_Left_1 = false;
		}
		if (p1.slideCnt > GameConst::SlideGroundFrames)
		{
			if (p1.slideCnt > GameConst::SlideRiseThreshold) p1.y += GameConst::SlideRiseStepY;
			else p1.y += GameConst::SlideDropStepY;
			if (p1.slideCnt > GameConst::SlideFastThreshold)
			{
				if (p1.x > GameConst::SlideMinX[0])
					p1.x -= GameConst::SlideFastSpeed;
			}
			else
			{
				if (p1.x > GameConst::SlideMinX[0])
					p1.x -= GameConst::SlideSlowSpeed;
			}
		}
		else p1.y = GameConst::PlayerGroundY;
	}
	if (isSlide_Left_2)
	{
		if (p2.slideCnt == 0)
		{
			p2.slideCnt = 0;
			isSlide_Left_2 = false;
		}
		if (p2.slideCnt > GameConst::SlideGroundFrames)
		{
			if (p2.slideCnt > GameConst::SlideRiseThreshold) p2.y += GameConst::SlideRiseStepY;
			else p2.y += GameConst::SlideDropStepY;
			if (p2.slideCnt > GameConst::SlideFastThreshold)
			{
				if (p2.x > GameConst::SlideMinX[1])
					p2.x -= GameConst::SlideFastSpeed;
			}
			else
			{
				if (p2.x > GameConst::SlideMinX[1])
					p2.x -= GameConst::SlideSlowSpeed;
			}
		}
		else p2.y = GameConst::PlayerGroundY;
	}
	if (isSlide_Right_1)
	{
		if (p1.slideCnt == 0)
		{
			p1.slideCnt = 0;
			isSlide_Right_1 = false;
		}
		if (p1.slideCnt > GameConst::SlideGroundFrames)
		{
			if (p1.slideCnt > GameConst::SlideRiseThreshold) p1.y += GameConst::SlideRiseStepY;
			else p1.y += GameConst::SlideDropStepY;
			if (p1.slideCnt > GameConst::SlideFastThreshold)
			{
				if (p1.x < GameConst::SlideMaxX[0])
					p1.x += GameConst::SlideFastSpeed;
			}
			else
			{
				if (p1.x < GameConst::SlideMaxX[0])
					p1.x += GameConst::SlideSlowSpeed;
			}
		}
		else p1.y = GameConst::PlayerGroundY;
	}
	if (isSlide_Right_2)
	{
		if (p2.slideCnt == 0)
		{
			p2.slideCnt = 0;
			isSlide_Right_2 = false;
		}
		if (p2.slideCnt > GameConst::SlideGroundFrames)
		{
			if (p2.slideCnt > GameConst::SlideRiseThreshold) p2.y += GameConst::SlideRiseStepY;
			else p2.y += GameConst::SlideDropStepY;
			if (p2.slideCnt > GameConst::SlideFastThreshold)
			{
				if (p2.x < GameConst::SlideMaxX[1])
					p2.x += GameConst::SlideFastSpeed;
			}
			else
			{
				if (p2.x < GameConst::SlideMaxX[1])
					p2.x += GameConst::SlideSlowSpeed;
			}
		}
		else p2.y = GameConst::PlayerGroundY;
	}
}

void moveLeft()
{
	if (isD && p1.x > GameConst::PlayerMinX[0])
	{
		if (!p1.evil)
			p1.x -= GameConst::MoveSpeed;
		else
			p1.x -= GameConst::AwakenedMoveSpeed;
	}
	if (isLeft && p2.x > GameConst::PlayerMinX[1])
	{
		if (!p2.evil)
			p2.x -= GameConst::MoveSpeed;
		else
			p2.x -= GameConst::AwakenedMoveSpeed;
	}
}

void moveRight()
{
	if (isG && p1.x < GameConst::PlayerMaxX[0])
	{
		if (!p1.evil)
			p1.x += GameConst::MoveSpeed;
		else
			p1.x += GameConst::AwakenedMoveSpeed;
	}
	if (isRight && p2.x < GameConst::PlayerMaxX[1])
	{
		if (!p2.evil)
			p2.x += GameConst::MoveSpeed;
		else
			p2.x += GameConst::AwakenedMoveSpeed;
	}
}
