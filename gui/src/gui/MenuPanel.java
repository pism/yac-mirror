package gui;

import gui.couple.CoupleSelectionGui;

import java.awt.BorderLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.ImageIcon;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingConstants;

import util.LittleHelper;

public class MenuPanel extends JPanel {

	private static final long serialVersionUID = 8475751505006519027L;
	
	private static final String HINT_EMPTY = "New Coupling";
	
	private static final String HINT_PADDING = "            ";
	
	private JLabel hint;

	public MenuPanel() {
		createLayout();
	}
	
	private void createLayout() {
		setLayout(new BorderLayout());
		setBorder(BorderFactory.createEtchedBorder());
		
		ImageIcon leftButtonIcon = LittleHelper.createImageIcon(
				"/img/settings.png");
		JButton settingsButton = new JButton(leftButtonIcon);
		settingsButton.addActionListener(new ActionListener() {
		    @SuppressWarnings("unused")
			public void actionPerformed(ActionEvent e) {
		        new CoupleSelectionGui();
		    }
		});
		add(settingsButton, BorderLayout.LINE_START);
		
		hint = new JLabel(HINT_EMPTY + HINT_PADDING);
		hint.setHorizontalAlignment(SwingConstants.CENTER);
		add(hint, BorderLayout.CENTER);
	}
	
	public void setHint(String title) {
		hint.setText(title + HINT_PADDING);
	}
	
}
