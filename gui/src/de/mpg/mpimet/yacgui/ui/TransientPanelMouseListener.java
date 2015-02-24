package de.mpg.mpimet.yacgui.ui;

import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;

import de.mpg.mpimet.yacgui.controller.GuiController;

public class TransientPanelMouseListener implements MouseListener {
	
	private TransientPanel parent;
	private GuiController controller;
	
	public TransientPanelMouseListener(TransientPanel parent) {
		this.parent = parent;
		controller = GuiController.getInstance();
	}

	@Override
	public void mouseClicked(MouseEvent arg0) {
		controller.reactToClickEvent(parent, parent.getAlign(), parent.getIndex());
	}

	@Override
	public void mouseEntered(MouseEvent arg0) {}

	@Override
	public void mouseExited(MouseEvent arg0) {}

	@Override
	public void mousePressed(MouseEvent arg0) {}

	@Override
	public void mouseReleased(MouseEvent arg0) {}

}
