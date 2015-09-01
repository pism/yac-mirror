package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.Component;
import java.awt.Dimension;
import java.awt.FlowLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JComponent;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.ui.dialog.CouplingDialog;
import de.mpg.mpimet.yacgui.xml.TransientCouple;

public abstract class AbstractTab extends JPanel {
	
	private static final String USE_AS_DEFAULT_LABEL = "Use these parameters as default";
	private static final String FORGET_DEFAULT_LABEL = "Forget default parameters";
	private static final String DEFAULT_TITLE = "Default parameters";
	private static final String USE_DEFAULT_LABEL = "Load default params";	
	
	public interface onCouplingDialogEventsListener {
		void updateWindowSize();
		void onSaveButtonClick();
		void onLoadDefaultButtonClickListener();
		void onSaveDefaultButtonClickListener();
	}

	private static final long serialVersionUID = 2049961763853894034L;

	private static final String LABEL_SAVE = "Save";
	private static final String LABEL_CLOSE = "Close";
	private static final int BUTTONS_VIEW_HEIGHT = 150;
	
	protected onCouplingDialogEventsListener onDialogEventsListener;
	
	protected String dialogDescription;
	protected TransientCouple transientCouple;
	
	public AbstractTab(onCouplingDialogEventsListener onDialogEventslistener, 
			String dialogDescription, TransientCouple transientCouple) {
		this.onDialogEventsListener = onDialogEventslistener;
		this.dialogDescription = dialogDescription;
		this.transientCouple = transientCouple;
	}
	
	protected void createLayout() {
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));
		add(createCaption());
		add(createCenterPanel());
		add(createDefaultButtonsPanel());
		add(createButtonsPanel());
		
		onDialogEventsListener.updateWindowSize();
	}
	
	private JPanel createDefaultButtonsPanel() {
		JPanel panel = new JPanel(new FlowLayout());

		//default button
		final JButton saveDefaultBut = new JButton();
		final JButton loadDefaultBut = new JButton(USE_DEFAULT_LABEL);

		if (!GuiController.getInstance().hasDefaultCouplingParams()) {
			saveDefaultBut.setText(USE_AS_DEFAULT_LABEL);
			loadDefaultBut.setEnabled(false);
		} else {
			saveDefaultBut.setText(FORGET_DEFAULT_LABEL);
		}
		
		saveDefaultBut.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				
				if (!GuiController.getInstance().hasDefaultCouplingParams()) {
					onDialogEventsListener.onSaveDefaultButtonClickListener();
					
					saveDefaultBut.setText(FORGET_DEFAULT_LABEL);
					loadDefaultBut.setEnabled(true);
				} else {
					GuiController.getInstance().setDefaultCouplingParams(null);
					saveDefaultBut.setText(USE_AS_DEFAULT_LABEL);
					loadDefaultBut.setEnabled(false);
				}
			}
		});
		
		loadDefaultBut.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				onDialogEventsListener.onLoadDefaultButtonClickListener();
			}
		});
		panel.add(saveDefaultBut);
		panel.add(loadDefaultBut);
		
		panel.setBorder(BorderFactory.createTitledBorder(DEFAULT_TITLE));
		panel.setMaximumSize(new Dimension(Integer.MAX_VALUE, BUTTONS_VIEW_HEIGHT));
		return panel;
	}

	protected JLabel createCaption() {
		JLabel label = new JLabel(convertToMultiline(dialogDescription));
		label.setAlignmentX(Component.CENTER_ALIGNMENT);
		label.setBorder(new EmptyBorder(5, 5, 5, 5));
		return label;
	}
	
	public static String convertToMultiline(String orig) {
	    return "<html>" + orig.replaceAll("\n", "<br>") + "</html>";
	}
	
	protected abstract JComponent createCenterPanel();
	public abstract void loadParameters();
		
	protected JPanel createButtonsPanel() {
		JPanel bottom = new JPanel();
		final JButton saveButton = new JButton(LABEL_SAVE);
		saveButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				if (onDialogEventsListener != null) {
					onDialogEventsListener.onSaveButtonClick();
				}
			}
		});
		bottom.add(saveButton);
		final JButton closeButton = new JButton(LABEL_CLOSE);
		closeButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				((CouplingDialog) AbstractTab.this.onDialogEventsListener).dispose();
			}
		});
		bottom.add(closeButton);
		bottom.setMaximumSize(new Dimension(Integer.MAX_VALUE, BUTTONS_VIEW_HEIGHT));
		return bottom;
	}
}
