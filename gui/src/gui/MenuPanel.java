package gui;

import java.awt.BorderLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.ImageIcon;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingConstants;

public class MenuPanel extends JPanel {

	private static final long serialVersionUID = 8475751505006519027L;
	
	private static final String HINT_EMPTY = "New Coupling            ";
	
	private JLabel hint;

	public MenuPanel() {
		createLayout();
	}
	
	private void createLayout() {
		setLayout(new BorderLayout());
		setBorder(BorderFactory.createEtchedBorder());
		
		ImageIcon leftButtonIcon = createImageIcon("/img/settings.png");
		JButton settingsButton = new JButton(leftButtonIcon);
		settingsButton.addActionListener(new ActionListener() {
		    //This method will be called whenever you click the button.
		    @SuppressWarnings("unused")
			public void actionPerformed(ActionEvent e) {
		        new ComponentGui();
		    }
		});
		add(settingsButton, BorderLayout.LINE_START);
		
		hint = new JLabel(HINT_EMPTY);
		hint.setHorizontalAlignment(SwingConstants.CENTER);
		add(hint, BorderLayout.CENTER);
	}
	
	/** 
	 * @returns ImageIcon, or null if the path was invalid. 
	 */
    private static ImageIcon createImageIcon(String path) {
        java.net.URL imgURL = MenuPanel.class.getResource(path);
        if (imgURL != null) {
            return new ImageIcon(imgURL);
        }
		System.err.println("Couldn't find file: " + path);
		return null;
    }
}
