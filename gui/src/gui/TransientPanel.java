package gui;

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Point;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.JCheckBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingConstants;

import util.Align;

/**
 * javax.swing.JPanel for Transient.<br>
 * 
 * Visualizes transient of component with coupling information.
 */
public class TransientPanel extends JPanel implements ActionListener {
	
	private static final long serialVersionUID = 839446233619483048L;
	private static final Color TRANSIENT_BACKGROUND = Color.white;
	private static final Dimension TRANSIENT_MAX_SIZE = new Dimension(250, 25);
	private static final int TRANSIENT_GAP = 5;

	private GuiController guiController;
	private final Align align;
	private final int index;
	private final JCheckBox checkBox;
	private Point checkBoxPosition;

	/**
	 * @param transientStandardName transient standard name of transient
	 * @param index position where to appear on the panel
	 */
	public TransientPanel(String transientStandardName, int index, Align align) {
		this.index = index;
		this.align = align;
		guiController = GuiController.getInstance();
		checkBox = new JCheckBox();
		setLayout(new BoxLayout(this, BoxLayout.LINE_AXIS));
		setBackground(TRANSIENT_BACKGROUND);
		setMaximumSize(TRANSIENT_MAX_SIZE);
		JLabel label = new JLabel(transientStandardName, SwingConstants.LEFT);
		label.setBorder(BorderFactory.createEmptyBorder(TRANSIENT_GAP,
				TRANSIENT_GAP, TRANSIENT_GAP, TRANSIENT_GAP));

		switch (align) {
		case LEFT:
			add(label);
			add(Box.createHorizontalGlue());
			checkBox.setBackground(TRANSIENT_BACKGROUND);
			add(checkBox);
			break;
		case RIGHT:
			checkBox.setBackground(TRANSIENT_BACKGROUND);
			add(checkBox);
			add(Box.createRigidArea(new Dimension(TRANSIENT_GAP, 0)));
			add(label);
			break;
		default:
			add(label);
			break;
		}

		checkBox.addActionListener(this);
	}

	/**
	 * @return position of CheckBox relative to GlassPane
	 */
	public Point getCheckBoxPosition() {
		if (checkBoxPosition == null) {
			calculateCheckBoxPosition();
		}
		return checkBoxPosition;
	}

	/**
	 * Uncheck the CheckBox.
	 */
	public void uncheck() {
		if (checkBox.isSelected()) {
			checkBox.setSelected(false);
		}
	}

	/**
	 * Specifies behavior of checking/unchecking CheckBox.
	 */
	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * java.awt.event.ActionListener#actionPerformed(java.awt.event.ActionEvent)
	 */
	@Override
	public void actionPerformed(ActionEvent arg0) {
		
		// if the other side is not loaded do nothing
		if (!guiController.guiStateisFullyLoaded()) {
			guiController.uncheckAll(align);
			return;
		}

		// checkbox has been unchecked
		if (!checkBox.isSelected()) {		
			guiController.resetSelectedTransients();
			if (guiController.isConnectedTransient(align, index)) {
				disconnect();
			}
			return;
		}

		// if checkBox position has not been calculated yet, do it now
		if (checkBoxPosition == null) {
			calculateCheckBoxPosition();
		}

		// checkbox has been checked
		guiController.uncheckOtherTransientCheckBoxes(align, index);
		guiController.setLastSelectedTransient(align, index);		
		if (guiController.hasSelectedTransient(align.getOther())) {

			// connect to other side and draw line
			guiController.connectTransientToOtherSide(align, index);

			// set last selected to 0
			guiController.resetSelectedTransients();
		}
	}

	/**
	 * Calculates the position of CheckBox relative to GlassPane and saves it in
	 * member checkBoxPosition.
	 */
	private void calculateCheckBoxPosition() {
		int x = checkBox.getX();
		int y = checkBox.getY();
		y += checkBox.getHeight() / 2;
		if (align.isLeft()) {
			x += checkBox.getWidth();
		}
		checkBoxPosition = guiController.getPointOnGlassPane(this, x, y);
	}

	/**
	 * Disconnect this transient from transient on other component.
	 */
	private void disconnect() {
		guiController.uncheckOtherTransientCheckBoxes(align, index);
		guiController.disconnectTransient(align, index);
		guiController.uncheckTransientCheckBoxes(align.getOther());		
	}

}
