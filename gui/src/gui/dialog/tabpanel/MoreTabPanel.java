package gui.dialog.tabpanel;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.FlowLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.ButtonGroup;
import javax.swing.JCheckBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JRadioButton;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import util.Default;
import xml.DebugMode;

import model.Connection;

import controller.GuiController;

import gui.dialog.collector.Collector;

public class MoreTabPanel extends TabPanel {

	private static final long serialVersionUID = -4615817689584953223L;

	private static final String TITLE_MORE = "More";

	private Double maskValue = Default.MASK_VALUE;
	private DebugMode debugMode = Default.DEBUG_MODE;
	private boolean enforceWriteRestart = Default.ENFORCE_WRITE_RESTART;

	public MoreTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2);
		createLayout();
	}

	@Override
	protected void collect() {
		GuiController.getInstance().setCouplingData(connection, maskValue,
				debugMode, enforceWriteRestart);
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_MORE);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createMoreOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
	}

	private JPanel createMoreOptionsPanel() {
		JPanel moreOptionsPanel = new JPanel();
		moreOptionsPanel.setLayout(new BoxLayout(moreOptionsPanel,
				BoxLayout.PAGE_AXIS));
		
		// debug mode
		JPanel debugModePanel = new JPanel();
		debugModePanel.setLayout(new BoxLayout(debugModePanel,
				BoxLayout.PAGE_AXIS));
		JLabel debugModeLabel = new JLabel("Debug mode: ");
		debugModeLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		debugModeLabel.setBorder(new EmptyBorder(5, 5, 5, 5));
		debugModePanel.add(debugModeLabel);
		
		// at source before interpolation
		final JCheckBox atSourceBeforeInterpolationCheckBox = 
				new JCheckBox(" at source before interpolation");
		atSourceBeforeInterpolationCheckBox.setAlignmentX(Component.CENTER_ALIGNMENT);
		atSourceBeforeInterpolationCheckBox.addActionListener(
				new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				debugMode.setAtSourceBeforeInterpolation(
						atSourceBeforeInterpolationCheckBox.isSelected());
			}
		});
		debugModePanel.add(atSourceBeforeInterpolationCheckBox);
		
		// at source after interpolation
		final JCheckBox atSourceAfterInterpolationCheckBox = 
				new JCheckBox(" at source after interpolation");
		atSourceAfterInterpolationCheckBox.setAlignmentX(Component.CENTER_ALIGNMENT);
		atSourceAfterInterpolationCheckBox.addActionListener(
				new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				debugMode.setAtSourceAfterInterpolation(
						atSourceAfterInterpolationCheckBox.isSelected());
			}
		});
		debugModePanel.add(atSourceAfterInterpolationCheckBox);
		
		// at target
		final JCheckBox atTargetCheckBox = 
				new JCheckBox(" at target");
		atTargetCheckBox.setAlignmentX(Component.CENTER_ALIGNMENT);
		atTargetCheckBox.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent e) {
				debugMode.setAtTarget(atTargetCheckBox.isSelected());
			}
		});
		debugModePanel.add(atTargetCheckBox);

		// enforce write-restart
		JPanel enforceWriteRestartPanel = new JPanel();
		enforceWriteRestartPanel.setLayout(new BoxLayout(enforceWriteRestartPanel,
				BoxLayout.PAGE_AXIS));
		JLabel enforceWriteRestartLabel = new JLabel("Enforce write restart: ");
		enforceWriteRestartLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		enforceWriteRestartPanel.add(enforceWriteRestartLabel);
		final JCheckBox enforceWriteRestartCheckBox = new JCheckBox(
				" enforce write-restart");
		enforceWriteRestartCheckBox.setAlignmentX(Component.CENTER_ALIGNMENT);
		enforceWriteRestartCheckBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				enforceWriteRestart = enforceWriteRestartCheckBox.isSelected();
			}
		});
		enforceWriteRestartPanel.add(enforceWriteRestartCheckBox);
		
		// mask value
		JPanel maskPanel = new JPanel();
		JLabel maskLabel = new JLabel("Mask value (optional): ");
		maskPanel.add(maskLabel);
		final JFormattedTextField maskValueTextField = new JFormattedTextField();
		maskValueTextField.setColumns(10);
		if (maskValue != null) {
			maskValueTextField.setValue(new Double(maskValue));
		}
		maskValueTextField.setHorizontalAlignment(JTextField.RIGHT);
		maskValueTextField.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				maskValue = (Double) maskValueTextField.getValue();
			}
		});
		maskPanel.add(maskValueTextField);
		
		moreOptionsPanel.add(debugModePanel);
		moreOptionsPanel.add(Box.createVerticalGlue());
		moreOptionsPanel.add(enforceWriteRestartPanel);
		moreOptionsPanel.add(Box.createVerticalGlue());
		moreOptionsPanel.add(maskPanel);
		return moreOptionsPanel;
	}

}
