#include "EmptyFrame.hpp"


EmptyFrame::EmptyFrame(QWidget* parent)
	: BaseFrame(parent)
{
	setFrameStyle(QFrame::NoFrame);
};