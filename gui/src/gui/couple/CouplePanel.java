package gui.couple;

import java.awt.Component;
import java.awt.ComponentOrientation;
import java.awt.Dimension;
import java.awt.FlowLayout;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.ImageIcon;
import javax.swing.JButton;
import javax.swing.JPanel;

import util.LittleHelper;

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
	
	private int id;

	public CouplePanel(int id) {
		this.id = id;
		createLayout();
	}
	
	/**
	 * TODO: set button size
	 */
	private void createLayout() {
		
		// init layout
		setLayout(new BoxLayout(CouplePanel.this, BoxLayout.LINE_AXIS));
		setBorder(BorderFactory.createTitledBorder(TITLE + id));
		setAlignmentX(Component.LEFT_ALIGNMENT);
		addRigidArea();
		
		// clear button
		ImageIcon clearIcon = LittleHelper.createImageIcon("/img/cross.png");
		buttonClear = new JButton(clearIcon);
		buttonClear.setEnabled(false);
		buttonClear.setToolTipText(TOOLTIP_CLEAR);
		add(buttonClear);
		addRigidArea();
		
		// left component
		buttonComponent1 = new JButton(INSTRUCTION);
		add(buttonComponent1);
		addRigidArea();
		
		// right component
		buttonComponent2 = new JButton(INSTRUCTION);
		add(buttonComponent2);
		addRigidArea();
		
		// button "go"
		ImageIcon goIcon = LittleHelper.createImageIcon("/img/arrow_right.png");
		buttonGo = new JButton(goIcon);
		buttonGo.setEnabled(false);
		buttonGo.setToolTipText(TOOLTIP_EDIT);
		add(buttonGo);		
		addRigidArea();
	}
	
	private void addRigidArea() {
		add(Box.createRigidArea(new Dimension(RIGID_H, RIGID_V)));
	}
}
