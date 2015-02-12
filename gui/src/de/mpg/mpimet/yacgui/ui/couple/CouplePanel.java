package de.mpg.mpimet.yacgui.ui.couple;

import java.awt.Component;
import java.awt.Dimension;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.ImageIcon;
import javax.swing.JButton;
import javax.swing.JPanel;

import de.mpg.mpimet.yacgui.controller.CoupleSelectionController;
import de.mpg.mpimet.yacgui.utils.Helper;

public class CouplePanel extends JPanel {

	private static final long serialVersionUID = -6234989899549396505L;
	
	private static final String TITLE = "Couple ";
	private static final String INSTRUCTION = "Load component";
	private static final String TOOLTIP_CLEAR = "clear";
	private static final String TOOLTIP_EDIT = "edit coupling";
	private static final int RIGID_H = 10;
	private static final int RIGID_V = 36;
	
	private JButton buttonClear;
	private JButton buttonComponent1;
	private JButton buttonComponent2;
	private JButton buttonGo;
	
	private CoupleSelectionController controller;
	
	private int index;

	public CouplePanel(int index) {
		this.index = index;
		controller = CoupleSelectionController.getInstance();
		controller.registerCouplePanel(this, index);
		createLayout();
	}
	
	public void updateComponent1Title(String title) {
		buttonComponent1.setText(title);
	}
	
	public void updateComponent2Title(String title) {
		buttonComponent2.setText(title);
	}
	
	public void resetTitles() {
		buttonComponent1.setText(INSTRUCTION);
		buttonComponent2.setText(INSTRUCTION);
	}
	
	public void enableButtons() {
		buttonClear.setEnabled(true);
		buttonGo.setEnabled(true);
	}
	
	public void disableButtons() {
		buttonClear.setEnabled(false);
		buttonGo.setEnabled(false);
	}
	
	/**
	 * TODO: set button size
	 */
	private void createLayout() {
		
		// init layout
		setLayout(new BoxLayout(CouplePanel.this, BoxLayout.LINE_AXIS));
		setBorder(BorderFactory.createTitledBorder(TITLE + index));
		setAlignmentX(Component.LEFT_ALIGNMENT);
		addRigidArea();
		
		// clear button
		ImageIcon clearIcon = Helper.createImageIcon("/img/cross.png");
		buttonClear = new JButton(clearIcon);
		buttonClear.setEnabled(false);
		buttonClear.setToolTipText(TOOLTIP_CLEAR);
		buttonClear.addActionListener(new ActionListener() {
			public void actionPerformed(ActionEvent e) {
		        controller.clearSelection(index);
		    }
		});
		add(buttonClear);
		addRigidArea();
		
		// left component button
		buttonComponent1 = new JButton(INSTRUCTION);
		buttonComponent1.addActionListener(new ActionListener() {
			public void actionPerformed(ActionEvent e) {
		        controller.loadComponent1(index);
		    }
		});
		add(buttonComponent1);
		addRigidArea();
		
		// right component button
		buttonComponent2 = new JButton(INSTRUCTION);
		buttonComponent2.addActionListener(new ActionListener() {
			public void actionPerformed(ActionEvent e) {
		        controller.loadComponent2(index);
		    }
		});
		add(buttonComponent2);
		addRigidArea();
		
		// button "go"
		ImageIcon goIcon = Helper.createImageIcon("/img/arrow_right.png");
		buttonGo = new JButton(goIcon);
		buttonGo.setEnabled(false);
		buttonGo.setToolTipText(TOOLTIP_EDIT);
		buttonGo.addActionListener(new ActionListener() {
			public void actionPerformed(ActionEvent e) {
		        controller.editCoupling(index);
		    }
		});
		add(buttonGo);		
		addRigidArea();
	}
	
	private void addRigidArea() {
		add(Box.createRigidArea(new Dimension(RIGID_H, RIGID_V)));
	}
}
